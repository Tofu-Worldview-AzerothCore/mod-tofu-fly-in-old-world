/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license: https://github.com/azerothcore/azerothcore-wotlk/blob/master/LICENSE-AGPL3
 */

/*
 * mod-fly-in-old-world: flying in Eastern Kingdoms and Kalimdor, for characters that learned the spell for it.
 *
 * The module's SQL and the patched client AreaTable.dbc (tools/gen_areatable.py) mark both maps flyable.
 * The player hook then decides who may fly there; Outland, Northrend, and every other map are left to the core.
 * The spell hook names the missing skill when that is what stops a flying mount or flight form, in the old world and in Northrend.
 */

#include "AllSpellScript.h"
#include "Config.h"
#include "DBCStores.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellInfo.h"

#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"

namespace
{
    constexpr uint32 SPELL_HOMELAND_FLYING = 900100; // Tofu Worldview's own spell (internal repo, tofu_2026_12_29_01_homeland_flying.sql)
    constexpr uint32 SPELL_COLD_WEATHER_FLYING = 54197;

    // Numbers the 3.3.5a client has no text for. Tofu UI gives them theirs (FlyingErrors.lua: SPELL_FAILED_CUSTOM_ERROR_68 and _69).
    constexpr SpellCustomErrors ERROR_NEEDS_HOMELAND_FLYING = SpellCustomErrors(68);
    constexpr SpellCustomErrors ERROR_NEEDS_COLD_WEATHER_FLYING = SpellCustomErrors(69);

    struct FlyInOldWorldConfig
    {
        bool enabled = true;
        uint32 requiredSpell = SPELL_HOMELAND_FLYING;
        bool nameMissingSkill = true;
        bool announce = true;
    };

    // Written on the world thread at startup and on ".reload config"; read by the hooks on map threads. Plain values, as in the core's own config reads.
    FlyInOldWorldConfig config;

    bool IsOldWorld(uint32 mapId, uint32 zoneId)
    {
        uint32 const virtualMap = GetVirtualMapForMapAndZone(mapId, zoneId);
        return virtualMap == MAP_EASTERN_KINGDOMS || virtualMap == MAP_KALIMDOR;
    }

    // Random and addclass bots, which nobody trains. A player's own characters, played or as bots, are not among them.
    bool IsServerBot(Player* player)
    {
        return !IsRealPlayer(player) && (sRandomPlayerbotMgr.IsRandomBot(player) || sRandomPlayerbotMgr.IsAddclassBot(player));
    }

    bool MayFlyInOldWorld(Player* player)
    {
        if (!config.enabled)
            return false;
        return config.requiredSpell == 0 || player->HasSpell(config.requiredSpell) || IsServerBot(player);
    }

    bool IsFlyingMountOrForm(SpellInfo const* info)
    {
        return info->HasAttribute(SPELL_ATTR4_ONLY_FLYING_AREAS) && (info->HasAura(SPELL_AURA_MOUNTED) || info->HasAura(SPELL_AURA_MOD_SHAPESHIFT));
    }
}

class FlyInOldWorldPlayerScript : public PlayerScript
{
public:
    FlyInOldWorldPlayerScript() : PlayerScript("FlyInOldWorldPlayerScript", { PLAYERHOOK_ON_CAN_PLAYER_FLY_IN_ZONE }) { }

    bool OnPlayerCanFlyInZone(Player* player, uint32 mapId, uint32 zoneId, SpellInfo const* /*bySpell*/) override
    {
        if (!player || !IsOldWorld(mapId, zoneId))
            return true; // not ours: the core's own rules decide

        return MayFlyInOldWorld(player);
    }
};

// The core calls this before its own checks of a cast. Everything but the missing skill keeps the stock error: indoors, Dalaran and other no-fly areas, combat.
class FlyInOldWorldSpellScript : public AllSpellScript
{
public:
    FlyInOldWorldSpellScript() : AllSpellScript("FlyInOldWorldSpellScript", { ALLSPELLHOOK_ON_SPELL_CHECK_CAST }) { }

    void OnSpellCheckCast(Spell* spell, bool strict, SpellCastResult& res) override
    {
        if (res != SPELL_CAST_OK || !strict || !config.nameMissingSkill || !spell || !IsFlyingMountOrForm(spell->m_spellInfo) || spell->IsTriggered())
            return;

        Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
        if (!player || !IsRealPlayer(player) || player->IsGameMaster() || player->IsInCombat() || !player->IsOutdoors())
            return;

        uint32 zoneId, areaId;
        player->GetZoneAndAreaId(zoneId, areaId);
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
        if (!area)
            area = sAreaTableStore.LookupEntry(zoneId);
        if (!area || !area->IsFlyable() || (area->flags & AREA_FLAG_NO_FLY_ZONE))
            return;

        SpellCustomErrors error;
        if (IsOldWorld(player->GetMapId(), zoneId))
        {
            // The text names Homeland Flying, so it is only for that spell.
            if (!config.enabled || config.requiredSpell != SPELL_HOMELAND_FLYING || player->HasSpell(SPELL_HOMELAND_FLYING))
                return;
            error = ERROR_NEEDS_HOMELAND_FLYING;
        }
        else if (GetVirtualMapForMapAndZone(player->GetMapId(), zoneId) == MAP_NORTHREND)
        {
            // The same rule as Player::canFlyInZone.
            if (spell->m_spellInfo->HasAttribute(SPELL_ATTR7_IGNORES_COLD_WEATHER_FLYING_REQUIREMENT) || player->HasSpell(SPELL_COLD_WEATHER_FLYING))
                return;
            error = ERROR_NEEDS_COLD_WEATHER_FLYING;
        }
        else
            return;

        spell->m_customError = error;
        res = SPELL_FAILED_CUSTOM_ERROR;
    }
};

class FlyInOldWorldWorldScript : public WorldScript
{
public:
    FlyInOldWorldWorldScript() : WorldScript("FlyInOldWorldWorldScript", { WORLDHOOK_ON_AFTER_CONFIG_LOAD }) { }

    void OnAfterConfigLoad(bool reload) override
    {
        config.enabled = sConfigMgr->GetOption<bool>("FlyInOldWorld.Enable", true);
        config.requiredSpell = sConfigMgr->GetOption<uint32>("FlyInOldWorld.RequiredSpell", SPELL_HOMELAND_FLYING);
        config.nameMissingSkill = sConfigMgr->GetOption<bool>("FlyInOldWorld.NameMissingSkill", true);
        config.announce = sConfigMgr->GetOption<bool>("FlyInOldWorld.Announce", true);

        if (config.announce)
            LOG_INFO("module", "mod-fly-in-old-world: {} (enabled {}, required spell {}, name missing skill {}).", reload ? "config reloaded" : "loaded", config.enabled ? 1 : 0, config.requiredSpell, config.nameMissingSkill ? 1 : 0);
    }
};

void AddFlyInOldWorld()
{
    new FlyInOldWorldPlayerScript();
    new FlyInOldWorldSpellScript();
    new FlyInOldWorldWorldScript();
}
