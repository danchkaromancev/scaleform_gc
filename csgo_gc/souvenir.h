#pragma once

#include "gc_const_csgo.h"
#include "item_schema_const.h"

class ItemSchema;
class Item;

struct ItemDesc;

// opens souvenir packages: picks a skin from the package loot list, marks it as a
// tournament item and fills the sticker slots (event, teams, map/mvp) based on
// the tournament attributes of the package
class SouvenirOpening
{
public:
    explicit SouvenirOpening(const ItemSchema &itemSchema);

    bool OpenPackage(const Item &package, ItemDesc &desc);

private:
    bool ApplyTournamentStickers(ItemDesc &desc,
        uint32_t stickerSlotCount,
        bool dreamHack2013,
        const uint32_t (&stickerKits)[4]);

    const ItemSchema &m_itemSchema;
};
