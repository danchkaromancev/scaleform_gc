#include "stdafx.h"
#include "operation.h"

#include "gc_const.h"
#include "inventory.h"
#include "inventory_modify.h"
#include "item.h"
#include "item_schema_const.h"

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

    inventory.DestroyItem(modify, pass);

    return inventory.FinishChanges(
        modify,
        k_EGCItemCustomizationNotification_ActivateOperationCoin,
        { coinId });
}
