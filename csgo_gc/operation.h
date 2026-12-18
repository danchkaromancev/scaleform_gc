#pragma once

#include "inventory_messages.h"

class Inventory;
class InventoryModify;
class Item;

class Operation
{
public:
    // Redeem the legacy Operation Wildfire access pass for its bronze coin.
    static InventoryChangeMessages UseWildfirePass(
        Inventory &inventory,
        InventoryModify &modify,
        Item *pass);

    // Operation Wildfire campaigns: 7 = Wildfire, 8 = Gemini (co-op).
    // The client asks for a mission, we hand it a quest item.
    static InventoryChangeMessages RequestNewMission(
        Inventory &inventory,
        InventoryModify &modify,
        uint32_t campaignId,
        uint32_t missionId);

    // questRef is either the item id of the quest item or the quest id.
    // Reduces the points remaining and completes the mission when they reach zero.
    static InventoryChangeMessages ReportMissionProgress(
        Inventory &inventory,
        InventoryModify &modify,
        uint64_t questRef,
        uint32_t points);

    // called when the inventory is loaded
    static void RepairCoins(Inventory &inventory);

private:
    static Item *FindCoin(Inventory &inventory);
    static Item *FindQuestItem(Inventory &inventory, uint64_t questRef);

    // moves the campaign progress, stars and the coin forward, then removes the quest item
    static void CompleteMission(
        Inventory &inventory,
        InventoryModify &modify,
        Item &coin,
        Item &questItem);
};
