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
};
