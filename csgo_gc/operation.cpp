#include "stdafx.h"
#include "operation.h"

#include "config.h"
#include "gc_const.h"
#include "inventory.h"
#include "inventory_modify.h"
#include "item.h"
#include "item_schema_const.h"

namespace
{

bool IsWildfireCampaign(uint32_t campaignId)
{
    return campaignId == 7 || campaignId == 8;
}

AttributeDefIndex CampaignBitfieldAttribute(uint32_t campaignId)
{
    return campaignId == 7
        ? AttributeDefIndex::Campaign7CompletionBitfield
        : AttributeDefIndex::Campaign8CompletionBitfield;
}

AttributeDefIndex CampaignLastQuestAttribute(uint32_t campaignId)
{
    return campaignId == 7
        ? AttributeDefIndex::Campaign7LastCompletedQuest
        : AttributeDefIndex::Campaign8LastCompletedQuest;
}

bool IsWildfireCoin(ItemDefIndex defIndex)
{
    return defIndex == ItemDefIndex::OperationWildfireCoin
        || defIndex == ItemDefIndex::OperationWildfireCoinSilver
        || defIndex == ItemDefIndex::OperationWildfireCoinGold;
}

// "upgrade threshold" from the items_game: bronze -> silver at 9 stars, silver -> gold at 14
ItemDefIndex CoinForStars(uint32_t stars)
{
    if (stars >= 14)
    {
        return ItemDefIndex::OperationWildfireCoinGold;
    }

    if (stars >= 9)
    {
        return ItemDefIndex::OperationWildfireCoinSilver;
    }

    return ItemDefIndex::OperationWildfireCoin;
}

// the coin needs these to exist or the journal has nothing to show, the real gc
// generates them ("force_gc_to_generate" in the schema)
void EnsureCoinAttributes(const ItemSchema &schema, InventoryModify &modify, Item &coin)
{
    // everything the schema says the gc has to generate (operation stats, quest id, campaign progress...)
    // without these the journal shows "Missions Complete N/A" and the campaigns as not owned
    const ItemInfo *info = schema.GetItemInfo(coin.DefIndex());
    if (info)
    {
        for (const ItemAttributeInfo &attribute : info->m_attributes)
        {
            if (attribute.forceGenerate && !coin.HasAttribute(attribute.defIndex))
            {
                modify.SetItemAttribute(coin, attribute.defIndex, attribute.value);
            }
        }
    }

    const AttributeDefIndex counters[] = {
        AttributeDefIndex::QuestsComplete,
        AttributeDefIndex::OperationPoints,
        AttributeDefIndex::OperationBonusPoints,
        AttributeDefIndex::Campaign7CompletionBitfield,
        AttributeDefIndex::Campaign7LastCompletedQuest,
        AttributeDefIndex::Campaign8CompletionBitfield,
        AttributeDefIndex::Campaign8LastCompletedQuest,
    };

    for (AttributeDefIndex defIndex : counters)
    {
        if (!coin.HasAttribute(defIndex))
        {
            modify.SetItemAttribute(coin, defIndex, 0u);
        }
    }
}

} // namespace

InventoryChangeMessages Operation::UseWildfirePass(
    Inventory &inventory,
    InventoryModify &modify,
    Item *pass)
{
    if (!pass || pass->DefIndex() != ItemDefIndex::OperationWildfirePass)
    {
        return {};
    }

    // Wildfire has ended; redeeming the pass grants the commemorative bronze coin.
    ItemDesc coinDesc{};
    if (!inventory.m_itemSchema.GetItemDesc(
        ItemDefIndex::OperationWildfireCoin,
        ItemOriginBaseItem,
        UnacknowledgedEarned,
        coinDesc))
    {
        Platform::Print("Could not create Operation Wildfire coin from pass {}\n",
            pass->FullIdFor(inventory.AccountId()));
        return {};
    }

    Item &coin = inventory.CreateItem(modify, std::move(coinDesc));
    const uint64_t coinId = coin.FullIdFor(inventory.AccountId());

    // season access is static, the progress counters are ours to create
    EnsureCoinAttributes(inventory.m_itemSchema, modify, coin);

    inventory.DestroyItem(modify, pass);

    return inventory.FinishChanges(
        modify,
        k_EGCItemCustomizationNotification_ActivateOperationCoin,
        { coinId });
}

Item *Operation::FindCoin(Inventory &inventory)
{
    for (auto &[id, item] : inventory.m_items)
    {
        if (IsWildfireCoin(item.DefIndex()))
        {
            return &item;
        }
    }

    return nullptr;
}

Item *Operation::FindQuestItem(Inventory &inventory, uint64_t questRef)
{
    // by item id first
    Item *byId = inventory.FindItem(questRef);
    if (byId && byId->DefIndex() == ItemDefIndex::OperationQuest)
    {
        return byId;
    }

    // then by quest id
    for (auto &[id, item] : inventory.m_items)
    {
        if (item.DefIndex() == ItemDefIndex::OperationQuest
            && item.GetAttributeValue<uint32_t>(AttributeDefIndex::QuestId) == questRef)
        {
            return &item;
        }
    }

    return nullptr;
}

InventoryChangeMessages Operation::RequestNewMission(
    Inventory &inventory,
    InventoryModify &modify,
    uint32_t campaignId,
    uint32_t missionId)
{
    Platform::Print("Operation: mission request campaign {} mission {}\n", campaignId, missionId);

    if (!IsWildfireCampaign(campaignId))
    {
        Platform::Print("Operation: campaign {} is not supported (only 7 and 8, Operation Wildfire)\n", campaignId);
        return {};
    }

    const CampaignInfo *campaign = inventory.m_itemSchema.GetCampaign(campaignId);
    if (!campaign)
    {
        Platform::Print("Operation: campaign {} is missing from the item schema\n", campaignId);
        return {};
    }

    Item *coin = FindCoin(inventory);
    if (!coin)
    {
        Platform::Print("Operation: no Wildfire coin in the inventory, redeem the access pass first\n");
        return {};
    }

    // the client could send either the quest id (801) or the node number (1), accept both
    uint32_t questId = 0;
    for (const CampaignNodeInfo &node : campaign->m_nodes)
    {
        if (node.m_questId && node.m_questId == missionId)
        {
            questId = node.m_questId;
            break;
        }
    }

    if (!questId)
    {
        for (const CampaignNodeInfo &node : campaign->m_nodes)
        {
            if (node.m_questId && node.m_nodeId == missionId)
            {
                questId = node.m_questId;
                Platform::Print("Operation: treated {} as a node number, quest is {}\n", missionId, questId);
                break;
            }
        }
    }

    const QuestInfo *quest = questId ? inventory.m_itemSchema.GetQuest(questId) : nullptr;
    if (!quest)
    {
        Platform::Print("Operation: mission {} does not exist in campaign {}\n", missionId, campaignId);
        return {};
    }

    // one active copy of each mission
    for (auto &[id, item] : inventory.m_items)
    {
        if (item.DefIndex() == ItemDefIndex::OperationQuest
            && item.GetAttributeValue<uint32_t>(AttributeDefIndex::QuestId) == questId)
        {
            Platform::Print("Operation: mission {} is already active (item {})\n",
                questId, item.FullIdFor(inventory.AccountId()));
            return {};
        }
    }

    ItemDesc desc{};
    if (!inventory.m_itemSchema.GetItemDesc(
        ItemDefIndex::OperationQuest,
        ItemOriginBaseItem,
        UnacknowledgedQuestReward,
        desc))
    {
        Platform::Print("Operation: could not create a quest item (def {})\n", FromEnum(ItemDefIndex::OperationQuest));
        return {};
    }

    desc.attributes.emplace_back(AttributeDefIndex::QuestId, questId);
    desc.attributes.emplace_back(AttributeDefIndex::QuestPointsRemaining, quest->m_points);
    desc.attributes.emplace_back(AttributeDefIndex::CampaignId, campaignId);

    Item &questItem = inventory.CreateItem(modify, std::move(desc));
    Platform::Print("Operation: created mission {} ({} on {}, {} points) as item {}\n",
        questId, quest->m_gameMode, quest->m_map, quest->m_points,
        questItem.FullIdFor(inventory.AccountId()));

    if (GetConfig().m_operationInstantComplete)
    {
        CompleteMission(inventory, modify, *coin, questItem);
    }

    return inventory.FinishChanges(modify);
}

InventoryChangeMessages Operation::ReportMissionProgress(
    Inventory &inventory,
    InventoryModify &modify,
    uint64_t questRef,
    uint32_t points)
{
    Item *questItem = FindQuestItem(inventory, questRef);
    if (!questItem)
    {
        Platform::Print("Operation: progress for {} but no such active mission\n", questRef);
        return {};
    }

    Item *coin = FindCoin(inventory);
    if (!coin)
    {
        Platform::Print("Operation: progress reported but there is no coin\n");
        return {};
    }

    const uint32_t remaining = questItem->GetAttributeValue<uint32_t>(AttributeDefIndex::QuestPointsRemaining);
    const uint32_t left = points >= remaining ? 0 : remaining - points;

    Platform::Print("Operation: mission {} progress {} -> {} points remaining\n",
        questItem->GetAttributeValue<uint32_t>(AttributeDefIndex::QuestId), remaining, left);

    if (left)
    {
        modify.SetItemAttribute(*questItem, AttributeDefIndex::QuestPointsRemaining, left);
    }
    else
    {
        CompleteMission(inventory, modify, *coin, *questItem);
    }

    return inventory.FinishChanges(modify);
}

void Operation::CompleteMission(
    Inventory &inventory,
    InventoryModify &modify,
    Item &coin,
    Item &questItem)
{
    const uint32_t questId = questItem.GetAttributeValue<uint32_t>(AttributeDefIndex::QuestId);
    const uint32_t campaignId = questItem.GetAttributeValue<uint32_t>(AttributeDefIndex::CampaignId);

    const QuestInfo *quest = inventory.m_itemSchema.GetQuest(questId);
    const CampaignInfo *campaign = inventory.m_itemSchema.GetCampaign(campaignId);

    EnsureCoinAttributes(inventory.m_itemSchema, modify, coin);

    // mark the node as completed in the campaign progress
    if (campaign)
    {
        for (const CampaignNodeInfo &node : campaign->m_nodes)
        {
            if (node.m_questId != questId)
            {
                continue;
            }

            const int bit = static_cast<int>(node.m_nodeId) - GetConfig().m_operationBitBase;
            if (bit >= 0 && bit < 32)
            {
                const AttributeDefIndex bitfield = CampaignBitfieldAttribute(campaignId);
                const uint32_t value = coin.GetAttributeValue<uint32_t>(bitfield) | (1u << bit);
                modify.SetItemAttribute(coin, bitfield, value);

                Platform::Print("Operation: campaign {} node {} (quest {}) marked complete, bitfield {:#x} (bit {})\n",
                    campaignId, node.m_nodeId, questId, value, bit);
            }

            break;
        }
    }

    modify.SetItemAttribute(coin, CampaignLastQuestAttribute(campaignId), questId);

    modify.IncrementItemAttribute(coin, AttributeDefIndex::QuestsComplete, 1);

    // stars
    const uint32_t stars = coin.GetAttributeValue<uint32_t>(AttributeDefIndex::OperationPoints)
        + (quest ? quest->m_operationalPoints : 0);
    modify.SetItemAttribute(coin, AttributeDefIndex::OperationPoints, stars);

    // coin upgrade
    const ItemDefIndex upgraded = CoinForStars(stars);
    if (upgraded != coin.DefIndex())
    {
        ItemDesc desc = coin.GetDesc();
        desc.defIndex = upgraded;
        modify.UpdateFromDesc(coin, std::move(desc));
        Platform::Print("Operation: coin upgraded to def {}\n", FromEnum(upgraded));
    }

    if (quest && quest->m_rewardLootList.size())
    {
        // the wildfire quests have no reward lists in the schema; other seasons would need this
        Platform::Print("Operation: quest {} has reward list {} (rewards are not implemented)\n",
            questId, quest->m_rewardLootList);
    }

    Platform::Print("Operation: mission {} complete, {} stars\n", questId, stars);

    // the mission card goes away, replayable missions can be requested again
    inventory.DestroyItem(modify, &questItem);
}

// coins that were created without the generated attributes (older builds of this gc, inventory editors)
void Operation::RepairCoins(Inventory &inventory)
{
    InventoryModify modify;

    for (auto &[id, item] : inventory.m_items)
    {
        if (IsWildfireCoin(item.DefIndex()))
        {
            EnsureCoinAttributes(inventory.m_itemSchema, modify, item);
        }
    }

    if (modify.HasChanges())
    {
        Platform::Print("Operation: added missing attributes to the Wildfire coin\n");
    }

    // the client has not subscribed yet so this only saves the inventory
    inventory.FinishChanges(modify);
}
