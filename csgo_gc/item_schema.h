#pragma once

#include "gc_const_csgo.h"
#include "item_schema_const.h"
#include "item.h" // FIXME: avoid dragging this in...

class KeyValue;

struct ItemDesc;

enum class AttributeType
{
    Float,
    Uint32,
    String
};

struct ItemAttributeInfo
{
    AttributeDefIndex defIndex;
    ItemAttributeValue value;

    // "force_gc_to_generate" in the schema: the gc must put this on every instance of the item
    bool forceGenerate{ false };
};

class ItemInfo
{
public:
    explicit ItemInfo(ItemDefIndex defIndex);

    ItemDefIndex m_defIndex;
    std::string m_name;
    std::string m_imageInventory;
    Rarity m_rarity;
    Quality m_quality;
    uint32_t m_level;
    bool m_isCoupon;
    bool m_isSelfOpeningPurchase;
    uint32_t m_storageIcon; // rio2022 caskets only...
    uint32_t m_stickerSlotCount;
    std::string m_lootListName;
    bool m_willProduceStatTrak;

    std::vector<ItemAttributeInfo> m_attributes;
};

class PaintKitInfo
{
public:
    explicit PaintKitInfo(const KeyValue &key, float fallbackMinFloat, float fallbackMaxFloat);

    uint32_t m_defIndex;
    Rarity m_rarity;
    float m_minFloat;
    float m_maxFloat;
};

class StickerKitInfo
{
public:
    explicit StickerKitInfo(const KeyValue &key);

    uint32_t m_defIndex;
    Rarity m_rarity;

    // tournament stickers (souvenir packages)
    std::string m_name;
    uint32_t m_tournamentEventId;
    uint32_t m_tournamentTeamId;
    uint32_t m_tournamentPlayerId;
};

enum class TournamentStickerRole
{
    Event,
    Team,
    Player
};

class MusicDefinitionInfo
{
public:
    MusicDefinitionInfo(const KeyValue &key);

    uint32_t m_defIndex;
};

enum LootListItemType
{
    LootListItemNoAttribute,
    LootListItemPaintable,
    LootListItemSticker,
    LootListItemSpray,
    LootListItemPatch,
    LootListItemMusicKit,
};

struct LootListItem
{
    // for case opening: returns RarityUnusual for items of unusual quality
    Rarity CaseRarity() const;

    ItemDefIndex itemDefIndex{};
    LootListItemType type{ LootListItemNoAttribute };

    // paint/sticker/music kit
    uint32_t kitDefIndex{};

    // paint kit wear
    float minFloat{};
    float maxFloat{};

    // might differ from those specified in itemInfo
    // (based on paint kits, stattrak etc.)
    Rarity rarity{};
    Quality quality{};
};

struct LootList
{
    // we either have items or sublists, never both
    std::vector<LootListItem> items;
    std::vector<const LootList *> subLists;
    bool willProduceStatTrak{};
    bool isUnusual{};
    bool allEntriesAsAdditionalDrops{};
};

struct ItemSet
{
    // might as well parse to full blown loot list items
    std::vector<LootListItem> items;
};

inline uint64_t ItemToSetKey(ItemDefIndex item, uint32_t kit)
{
    return (static_cast<uint64_t>(item) << 32) | kit;
}

// operation missions (quest_definitions) and campaigns (campaign_definitions)
struct QuestInfo
{
    uint32_t m_questId{};
    uint32_t m_points{ 1 };
    uint32_t m_operationalPoints{};
    uint32_t m_xpReward{};
    std::string m_gameMode;
    std::string m_map;
    std::string m_rewardLootList;
};

struct CampaignNodeInfo
{
    uint32_t m_nodeId{};
    uint32_t m_questId{}; // zero for story only nodes (comics)
};

struct CampaignInfo
{
    uint32_t m_campaignId{};
    uint32_t m_seasonNumber{};
    std::vector<CampaignNodeInfo> m_nodes;
};

class ItemSchema
{
public:
    ItemSchema();

    // operations
    const QuestInfo *GetQuest(uint32_t questId) const;
    const CampaignInfo *GetCampaign(uint32_t campaignId) const;

    AttributeType GetAttributeType(AttributeDefIndex defIndex) const;

    // for case opening
    const LootList *GetCrateLootList(ItemDefIndex crateDefIndex) const;
    uint32_t GetCrateSupplyCrateSeries(ItemDefIndex crateDefIndex) const;

    // for case opening FIXME: do we want to keep this here???
    bool ItemDescForLootListItem(
        const LootListItem &lootListItem,
        bool statTrak,
        ItemOrigin origin,
        UnacknowledgedType unacknowledgedType,
        ItemDesc &desc) const;

    // souvenir packages
    const ItemInfo *GetItemInfo(ItemDefIndex defIndex) const;
    const StickerKitInfo *FindStickerKitByName(std::string_view name) const;
    bool IsSouvenirPackage(ItemDefIndex defIndex) const;

    // id is the team or player id, ignored for the event role. results are sorted by def index
    void GetTournamentStickerKits(TournamentStickerRole role, uint32_t eventId, uint32_t id,
        std::vector<const StickerKitInfo *> &kits) const;

    // distinct team/player ids that have sticker kits for the given tournament event
    void GetTournamentTeamIds(uint32_t eventId, std::vector<uint32_t> &ids) const;
    void GetTournamentPlayerIds(uint32_t eventId, std::vector<uint32_t> &ids) const;

    const ItemSet *ItemSetFromItemAndKit(ItemDefIndex item, uint32_t kit) const;

    // FIXME: see about merging with ItemDescForLootListItem
    bool GetCraftOutput(const LootListItem &item, float wear, bool statTrak, ItemDesc &desc) const;

    // item creation
    bool GetItemDesc(ItemDefIndex defIndex, ItemOrigin origin, UnacknowledgedType unacknowledgedType, ItemDesc &desc) const;
    bool GetPurchaseItemDescs(ItemDefIndex defIndex, std::vector<ItemDesc> &items, std::vector<ItemDesc> &casketedItems) const;

private:
    void ParseItems(const KeyValue *itemsKey, const KeyValue *prefabsKey);
    void ParseItemRecursive(ItemInfo &info, const KeyValue &itemKey, const KeyValue *prefabsKey);
    void ParseItemAttribute(ItemInfo &itemInfo, const KeyValue &attributeKey);
    void ParseAttributes(const KeyValue *attributesKey);
    void ParseStickerKits(const KeyValue *stickerKitsKey);
    void ParsePaintKits(const KeyValue *paintKitsKey);
    void ParsePaintKitRarities(const KeyValue *raritiesKey);
    void ParseMusicDefinitions(const KeyValue *musicDefinitionsKey);
    void ParseLootLists(const KeyValue *lootListsKey);
    void ParseRevolvingLootLists(const KeyValue *revolvingLootListsKey);
    void ParseItemSets(const KeyValue *itemSetsKey);
    void ParseQuests(const KeyValue *questsKey);
    void ParseCampaigns(const KeyValue *campaignsKey);

    bool ParseLootListItem(LootListItem &item, std::string_view name, bool isUnusual);

    // internal slop
    ItemInfo *ItemInfoByName(std::string_view name);
    StickerKitInfo *StickerKitInfoByName(std::string_view name);
    PaintKitInfo *PaintKitInfoByName(std::string_view name);
    MusicDefinitionInfo *MusicDefinitionInfoByName(std::string_view name);

    std::unordered_map<ItemDefIndex, ItemInfo> m_itemInfo;
    std::unordered_map<AttributeDefIndex, AttributeType> m_attributeTypes;

    // these shouldn't be needed at runtime, need to try factoring out later
    StringMap<AttributeDefIndex> m_attributeDefIndexes;
    StringMap<StickerKitInfo> m_stickerKitInfo;
    StringMap<PaintKitInfo> m_paintKitInfo;
    StringMap<MusicDefinitionInfo> m_musicDefinitionInfo;

    StringMap<LootList> m_lootLists;

    std::unordered_map<uint32_t, const LootList &> m_revolvingLootLists;

    std::unordered_map<uint32_t, QuestInfo> m_quests;
    std::unordered_map<uint32_t, CampaignInfo> m_campaigns;

    // garbage for arms deal contracts
    std::vector<ItemSet> m_itemSets;

    // look up what set item belongs to, paint kit and item def index combined into u64
    std::unordered_map<uint64_t, size_t> m_itemToSet;
};