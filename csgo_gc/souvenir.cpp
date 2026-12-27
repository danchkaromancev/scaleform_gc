#include "stdafx.h"
#include "souvenir.h"
#include "case_opening.h"
#include "item.h"
#include "item_schema.h"
#include "random.h"

namespace SouvenirTournament
{
    constexpr uint32_t DreamHack2013 = 1;
    constexpr uint32_t Katowice2014 = 3;
    constexpr uint32_t Cologne2014 = 4;
    constexpr uint32_t DreamHack2014 = 5;
    constexpr uint32_t Katowice2015 = 6;
    constexpr uint32_t Cologne2015 = 7;
    constexpr uint32_t Berlin2019 = 16;
    constexpr uint32_t Stockholm2021 = 18;
    constexpr uint32_t Paris2023 = 21;
}

namespace DreamHack2013Sticker
{
    constexpr float MinWear = 0.2f;
    constexpr float MaxWear = 0.3f;
    constexpr float MinScale = 1.0f;
    constexpr float MaxScale = 1.2f;
    constexpr float MinRotation = -10.0f;
    constexpr float MaxRotation = 10.0f;
}

constexpr uint32_t MaxStickerSlots = 6;

enum class SouvenirFormat
{
    Unknown,
    EventOnly, // dreamhack 2013
    FoilTeams, // katowice 2014, cologne 2014
    GoldTeams, // dreamhack 2014, katowice 2015
    GoldMvp,   // cologne 2015 - berlin 2019
    GoldMap,   // stockholm 2021 - paris 2023
};

static SouvenirFormat SouvenirFormatForEvent(uint32_t eventId)
{
    if (eventId == SouvenirTournament::DreamHack2013)
    {
        return SouvenirFormat::EventOnly;
    }

    if (eventId >= SouvenirTournament::Katowice2014 && eventId <= SouvenirTournament::Cologne2014)
    {
        return SouvenirFormat::FoilTeams;
    }

    if (eventId >= SouvenirTournament::DreamHack2014 && eventId <= SouvenirTournament::Katowice2015)
    {
        return SouvenirFormat::GoldTeams;
    }

    if (eventId >= SouvenirTournament::Cologne2015 && eventId <= SouvenirTournament::Berlin2019)
    {
        return SouvenirFormat::GoldMvp;
    }

    if (eventId >= SouvenirTournament::Stockholm2021 && eventId <= SouvenirTournament::Paris2023)
    {
        return SouvenirFormat::GoldMap;
    }

    return SouvenirFormat::Unknown;
}

static bool EndsWith(std::string_view value, std::string_view suffix)
{
    return value.size() >= suffix.size()
        && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// the attribute might be stored either as an integer or a float depending on the schema
static uint32_t AttributeAsUint32(const ItemAttributeValue &value)
{
    if (const uint32_t *u = std::get_if<uint32_t>(&value))
    {
        return *u;
    }

    if (const float *f = std::get_if<float>(&value))
    {
        return static_cast<uint32_t>(*f);
    }

    return 0;
}

template<typename Predicate>
static const StickerKitInfo *SelectStickerKit(
    const std::vector<const StickerKitInfo *> &candidates, Predicate predicate)
{
    std::vector<const StickerKitInfo *> matches;
    for (const StickerKitInfo *candidate : candidates)
    {
        if (predicate(*candidate))
        {
            matches.push_back(candidate);
        }
    }

    if (matches.empty())
    {
        return nullptr;
    }

    return Random::Select(matches);
}

static const StickerKitInfo *SelectEventStickerKit(
    const ItemSchema &schema, uint32_t eventId, SouvenirFormat format)
{
    std::vector<const StickerKitInfo *> candidates;
    schema.GetTournamentStickerKits(TournamentStickerRole::Event, eventId, 0, candidates);

    if (format == SouvenirFormat::EventOnly)
    {
        return SelectStickerKit(candidates, [](const StickerKitInfo &) { return true; });
    }

    if (eventId == SouvenirTournament::Katowice2014)
    {
        return SelectStickerKit(candidates, [](const StickerKitInfo &kit) {
            return kit.m_name.find("_gold_") != std::string::npos;
        });
    }

    if (eventId == SouvenirTournament::Cologne2014)
    {
        return schema.FindStickerKitByName("cologne2014_esl_c");
    }

    if (eventId == SouvenirTournament::DreamHack2014)
    {
        return schema.FindStickerKitByName("dhw2014_dhw");
    }

    return SelectStickerKit(candidates, [](const StickerKitInfo &kit) {
        return EndsWith(kit.m_name, "_gold");
    });
}

static const StickerKitInfo *SelectTeamStickerKit(
    const ItemSchema &schema, uint32_t eventId, uint32_t teamId, SouvenirFormat format)
{
    std::vector<const StickerKitInfo *> candidates;
    schema.GetTournamentStickerKits(TournamentStickerRole::Team, eventId, teamId, candidates);

    std::string_view suffix = (format == SouvenirFormat::FoilTeams) ? "_foil" : "_gold";
    return SelectStickerKit(candidates, [suffix](const StickerKitInfo &kit) {
        return EndsWith(kit.m_name, suffix);
    });
}

static const StickerKitInfo *SelectPlayerStickerKit(
    const ItemSchema &schema, uint32_t eventId, uint32_t playerId)
{
    std::vector<const StickerKitInfo *> candidates;
    schema.GetTournamentStickerKits(TournamentStickerRole::Player, eventId, playerId, candidates);

    return SelectStickerKit(candidates, [](const StickerKitInfo &kit) {
        return EndsWith(kit.m_name, "_gold");
    });
}

// package name is like crate_stockholm2021_promo_de_dust2, map sticker is stockh2021_de_dust2_gold
static const StickerKitInfo *MapStickerKit(const ItemSchema &schema, const ItemInfo *packageInfo)
{
    if (!packageInfo)
    {
        return nullptr;
    }

    size_t mapPosition = packageInfo->m_name.rfind("_de_");
    if (mapPosition == std::string::npos)
    {
        return nullptr;
    }

    std::string stickerName = packageInfo->m_name.substr(mapPosition + 1);
    stickerName += "_gold";
    return schema.FindStickerKitByName(stickerName);
}

SouvenirOpening::SouvenirOpening(const ItemSchema &itemSchema)
    : m_itemSchema{ itemSchema }
{
}

bool SouvenirOpening::OpenPackage(const Item &package, ItemDesc &desc)
{
    // souvenir packages use the regular crate loot lists, so just reuse the case
    // opening logic (rarity weights, no stattrak) for picking the skin
    CaseOpening caseOpening{ m_itemSchema };
    if (!caseOpening.SelectItemFromCrate(package.DefIndex(), desc))
    {
        Platform::Print("SouvenirOpening: failed to select item for package {}\n", FromEnum(package.DefIndex()));
        return false;
    }

    // opening a package is a crate acquisition, tournament quality marks it as a souvenir
    desc.quality = Quality::Tournament;

    // static tournament metadata comes from the package definition, instance
    // attributes identify the particular match and override those defaults
    const ItemInfo *packageInfo = m_itemSchema.GetItemInfo(package.DefIndex());

    uint32_t eventId = 0, stageId = 0, team0Id = 0, team1Id = 0, mvpId = 0;

    auto readAttribute = [&](AttributeDefIndex defIndex, uint32_t &out)
    {
        if (packageInfo)
        {
            for (const ItemAttributeInfo &attribute : packageInfo->m_attributes)
            {
                if (attribute.defIndex == defIndex)
                {
                    out = AttributeAsUint32(attribute.value);
                }
            }
        }

        for (const ItemAttribute &attribute : package.GetDesc().attributes)
        {
            if (attribute.DefIndex() == defIndex)
            {
                out = AttributeAsUint32(attribute.Value());
            }
        }
    };

    readAttribute(AttributeDefIndex::TournamentEventId, eventId);
    readAttribute(AttributeDefIndex::TournamentEventStageId, stageId);
    readAttribute(AttributeDefIndex::TournamentEventTeam0Id, team0Id);
    readAttribute(AttributeDefIndex::TournamentEventTeam1Id, team1Id);
    readAttribute(AttributeDefIndex::TournamentMvpAccountId, mvpId);

    // copy the match identification to the resulting item
    auto addAttribute = [&](AttributeDefIndex defIndex, uint32_t value)
    {
        if (!value)
        {
            return;
        }

        if (m_itemSchema.GetAttributeType(defIndex) == AttributeType::Float)
        {
            desc.attributes.emplace_back(defIndex, static_cast<float>(value));
        }
        else
        {
            desc.attributes.emplace_back(defIndex, value);
        }
    };

    SouvenirFormat format = SouvenirFormatForEvent(eventId);

    // packages in items_game only carry the event id, valve's gc picked the match
    // (teams, mvp) for every package it dropped. we have no matches, so pick them randomly
    if (format == SouvenirFormat::FoilTeams || format == SouvenirFormat::GoldTeams
        || format == SouvenirFormat::GoldMvp || format == SouvenirFormat::GoldMap)
    {
        if (!team0Id || !team1Id)
        {
            std::vector<uint32_t> teamIds;
            m_itemSchema.GetTournamentTeamIds(eventId, teamIds);

            // teams that were given by the package stay as they are
            std::erase_if(teamIds, [&](uint32_t id) { return id == team0Id || id == team1Id; });

            if (!team0Id && !teamIds.empty())
            {
                team0Id = Random::Select(teamIds);
                std::erase(teamIds, team0Id);
            }

            if (!team1Id && !teamIds.empty())
            {
                team1Id = Random::Select(teamIds);
            }
        }

        if (format == SouvenirFormat::GoldMvp && !mvpId)
        {
            std::vector<uint32_t> playerIds;
            m_itemSchema.GetTournamentPlayerIds(eventId, playerIds);

            if (!playerIds.empty())
            {
                mvpId = Random::Select(playerIds);
            }
        }
    }

    addAttribute(AttributeDefIndex::TournamentEventId, eventId);
    addAttribute(AttributeDefIndex::TournamentEventStageId, stageId);
    addAttribute(AttributeDefIndex::TournamentEventTeam0Id, team0Id);
    addAttribute(AttributeDefIndex::TournamentEventTeam1Id, team1Id);
    addAttribute(AttributeDefIndex::TournamentMvpAccountId, mvpId);
    if (eventId && format == SouvenirFormat::Unknown)
    {
        Platform::Print("SouvenirOpening: unsupported tournament event {}\n", eventId);
    }

    const StickerKitInfo *eventKit = nullptr;
    const StickerKitInfo *team0Kit = nullptr;
    const StickerKitInfo *team1Kit = nullptr;
    const StickerKitInfo *fourthKit = nullptr;

    if (format != SouvenirFormat::Unknown)
    {
        eventKit = SelectEventStickerKit(m_itemSchema, eventId, format);

        if (format != SouvenirFormat::EventOnly)
        {
            if (team0Id)
            {
                team0Kit = SelectTeamStickerKit(m_itemSchema, eventId, team0Id, format);
            }

            if (team1Id)
            {
                team1Kit = SelectTeamStickerKit(m_itemSchema, eventId, team1Id, format);
            }
        }

        if (eventId == SouvenirTournament::Katowice2014 && eventKit)
        {
            // fourth slot: the other gold foil (wolf / wolf skull)
            std::vector<const StickerKitInfo *> candidates;
            m_itemSchema.GetTournamentStickerKits(TournamentStickerRole::Event, eventId, 0, candidates);
            fourthKit = SelectStickerKit(candidates, [eventKit](const StickerKitInfo &kit) {
                return kit.m_defIndex != eventKit->m_defIndex && kit.m_name.find("_gold_") != std::string::npos;
            });
        }
        else if (format == SouvenirFormat::GoldMap)
        {
            fourthKit = MapStickerKit(m_itemSchema, packageInfo);
        }
        else if (format == SouvenirFormat::GoldMvp && mvpId)
        {
            fourthKit = SelectPlayerStickerKit(m_itemSchema, eventId, mvpId);
        }
    }

    uint32_t stickerKits[4] = {
        eventKit ? eventKit->m_defIndex : 0,
        team0Kit ? team0Kit->m_defIndex : 0,
        team1Kit ? team1Kit->m_defIndex : 0,
        fourthKit ? fourthKit->m_defIndex : 0,
    };

    if (format == SouvenirFormat::EventOnly)
    {
        // dreamhack 2013 has no teams/maps, fill all 4 slots with different event
        // stickers (as many as the schema has)
        std::vector<const StickerKitInfo *> eventKits;
        m_itemSchema.GetTournamentStickerKits(TournamentStickerRole::Event, eventId, 0, eventKits);

        for (size_t i = 0; i < 4 && !eventKits.empty(); i++)
        {
            size_t index = Random::Uint32(0, static_cast<uint32_t>(eventKits.size() - 1));
            stickerKits[i] = eventKits[index]->m_defIndex;
            eventKits.erase(eventKits.begin() + index);
        }
    }

    const ItemInfo *itemInfo = m_itemSchema.GetItemInfo(desc.defIndex);
    uint32_t stickerSlotCount = itemInfo ? itemInfo->m_stickerSlotCount : 0;

    Platform::Print("SouvenirOpening: event {} stage {} teams {}/{} mvp {} stickers {}/{}/{}/{} slots {}\n",
        eventId, stageId, team0Id, team1Id, mvpId,
        stickerKits[0], stickerKits[1], stickerKits[2], stickerKits[3], stickerSlotCount);

    return ApplyTournamentStickers(desc, stickerSlotCount,
        format == SouvenirFormat::EventOnly, stickerKits);
}

bool SouvenirOpening::ApplyTournamentStickers(ItemDesc &desc,
    uint32_t stickerSlotCount,
    bool dreamHack2013,
    const uint32_t (&stickerKits)[4])
{
    std::vector<uint32_t> kits;
    for (uint32_t kit : stickerKits)
    {
        if (kit)
        {
            kits.push_back(kit);
        }
    }

    if (kits.empty())
    {
        return true;
    }

    if (stickerSlotCount < 4)
    {
        // the schema count is unreliable on old builds (missing or incomplete "stickers"
        // block), all souvenir weapons have at least 4 slots
        Platform::Print("SouvenirOpening: sticker slot info for item def {} is {}, using 4\n",
            FromEnum(desc.defIndex), stickerSlotCount);
        stickerSlotCount = 4;
    }

    stickerSlotCount = std::min(stickerSlotCount, MaxStickerSlots);

    if (kits.size() > stickerSlotCount)
    {
        Platform::Print("SouvenirOpening: item def {} has {} sticker slots for {} stickers, dropping extras\n",
            FromEnum(desc.defIndex), stickerSlotCount, kits.size());
        kits.resize(stickerSlotCount);
    }

    // shuffle all valid slots and use the first N, this gives a uniform
    // assignment without placing two stickers in the same slot
    std::array<uint32_t, MaxStickerSlots> slots{};
    for (uint32_t slot = 0; slot < stickerSlotCount; slot++)
    {
        slots[slot] = slot;
    }

    for (size_t count = stickerSlotCount; count > 1; count--)
    {
        size_t other = Random::Uint32(0, static_cast<uint32_t>(count - 1));
        std::swap(slots[count - 1], slots[other]);
    }

    for (size_t i = 0; i < kits.size(); i++)
    {
        const uint32_t offset = slots[i] * 4;

        float wear = 0.0f;
        float scale = 1.0f;
        float rotation = 0.0f;

        if (dreamHack2013)
        {
            wear = Random::Float(DreamHack2013Sticker::MinWear, DreamHack2013Sticker::MaxWear);
            scale = Random::Float(DreamHack2013Sticker::MinScale, DreamHack2013Sticker::MaxScale);
            rotation = Random::Float(DreamHack2013Sticker::MinRotation, DreamHack2013Sticker::MaxRotation);
        }

        desc.attributes.emplace_back(ToEnum<AttributeDefIndex>(FromEnum(AttributeDefIndex::StickerId0) + offset), kits[i]);
        desc.attributes.emplace_back(ToEnum<AttributeDefIndex>(FromEnum(AttributeDefIndex::StickerWear0) + offset), wear);
        desc.attributes.emplace_back(ToEnum<AttributeDefIndex>(FromEnum(AttributeDefIndex::StickerScale0) + offset), scale);
        desc.attributes.emplace_back(ToEnum<AttributeDefIndex>(FromEnum(AttributeDefIndex::StickerRotation0) + offset), rotation);
    }

    return true;
}