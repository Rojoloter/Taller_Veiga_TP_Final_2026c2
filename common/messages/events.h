#ifndef MESSAGES_EVENTS_H
#define MESSAGES_EVENTS_H

#include <variant>

#include "mine_events.h"
#include "player_events.h"
#include "world_events.h"

/*
 * Lo que el game loop empuja a la cola de salida de cada cliente, y lo que
 * el cliente saca de su cola de entrada para dibujar.
 * */
using ServerMessage =
        std::variant<PlayerJoinedEvent, PlayerMovedEvent, PlayerLeftEvent, TimeUpdatedEvent,
                     InventoryUpdatedEvent, DayEndedEvent, NewDayEvent, ZoneEvent, SoilUpdatedEvent,
                     ChatMessageEvent, PlayerStatusEvent, WorldMapEvent, AnimalsEvent,
                     FurnitureEvent, PlayerActionEvent, PlayerConditionEvent, GiftOfferedEvent,
                     GiftClosedEvent, RocksEvent, EnemiesEvent, ChestContentsEvent,
                     ChestClosedEvent, LootEvent, GameCompletedEvent, FlamesEvent, MineChestsEvent,
                     BloodEvent>;

#endif
