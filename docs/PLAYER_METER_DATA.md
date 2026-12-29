# Player meter data sources

Research status: public native references and community Scaleform research. Not yet verified against the user's installed GTA V Legacy build.

## Health

| Native | Hash | Return type | Use |
|---|---|---|---|
| `GET_ENTITY_HEALTH(entity)` | `0xEEF059FAD016D209` | int | Current ped/entity health |
| `GET_ENTITY_MAX_HEALTH(entity)` | `0x15D757606D170C3C` | int | Maximum ped/entity health |

The documented current-health native returns an integer. Public documentation notes that health is internally floating point and that the native casts it to int. If the ring must match the original HUD exactly, the existing minimap Scaleform's own live value-update path should be preferred over a competing polling path unless testing proves otherwise.

## Armor

| Native | Hash | Return type | Use |
|---|---|---|---|
| `GET_PED_ARMOUR(ped)` | `0x9483AF821605B1D8` | int | Current armor |
| `GET_PLAYER_MAX_ARMOUR(player)` | `0x92659B4CE1863CB3` | int | Maximum player armor |

The maximum should be read rather than hard-coded, because the ring's normalization must follow the actual configured player maximum.

## Special ability

The public native references examined identify these state checks:

| Native | Hash | Return type |
|---|---|---|
| `IS_SPECIAL_ABILITY_ACTIVE(player, p1)` | `0x3E5F7FC85D854E15` | BOOL |
| `IS_SPECIAL_ABILITY_ENABLED(player, p1)` | `0xB1D200FE26AEF3CB` | BOOL |
| `IS_SPECIAL_ABILITY_METER_FULL(player, p1)` | `0x05A1FE504B7F2587` | BOOL |
| `IS_SPECIAL_ABILITY_UNLOCKED(playerModel)` | `0xC6017F6A6CDFA694` | BOOL |

These functions expose state, not the current meter percentage. In particular:

- A full/not-full boolean cannot represent a continuous charge level.
- `SPECIAL_ABILITY_CHARGE_NORMALIZED` (`0xA0696A65F009EE18`) changes the charge meter; it is not a getter.
- Fill, deplete, and charge natives must not be used to try to read the meter.

The preferred path is to preserve the game's own minimap Scaleform update flow for the ability bar, then change only its presentation into the yellow third of the ring. If that path does not expose enough information, the exact Legacy build's internal state must be researched before any custom read is implemented.

## Project rule

No fabricated or approximated meter values. A segment may be implemented only when its input is a verified live game value. For the special ability, the current evidence favors adapting the original Scaleform path rather than polling a nonexistent documented scalar native.

## References

- GTA V NativeDB — `GET_ENTITY_HEALTH`: https://alloc8or.re/gta5/nativedb/?n=0xEEF059FAD016D209
- LS:MP — `GET_ENTITY_MAX_HEALTH`: https://lsmp.gg/docs/natives/entity/get-entity-max-health
- LS:MP — `GET_PLAYER_MAX_ARMOUR`: https://lsmp.gg/docs/natives/player/get-player-max-armour
- LS:MP — `IS_SPECIAL_ABILITY_METER_FULL`: https://lsmp.gg/docs/natives/player/is-special-ability-meter-full
- LS:MP — PLAYER native list: https://lsmp.gg/docs/natives/player
- Scaleform health/armor/ability research: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
