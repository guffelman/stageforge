import table from "../../game/actor_settings.json";
import itemTable from "../../game/items.json";
import type {Command, Edit, ListedObject, LiveFields, Triple} from "../state/protocol";
import {FIRST_ROOM_SWITCH, LAST_SWITCH} from "./gameFlags";

type Word = "params" | "angleX" | "angleZ";
type Kind = "story" | "chest" | "taken" | "number" | "item" | "switch" | "path" | "event" | "distance" | "flag" | "choice" | "talk" | "effect" | "size" | "camera";
type Values = Pick<ListedObject, "name" | "params" | "angle">;

export interface Setting {
  label: string;
  kind: Kind;
  word: Word;
  shift: number;
  bits: number;
  choices: [number, string][];
}

const AXIS = {angleX: 0, angleZ: 2} as const;
const SWITCH_LIVES: [number, string][] = [
  [128, "Saved with the game"],
  [FIRST_ROOM_SWITCH, "Forgotten on leaving the area"],
  [224, "Forgotten a few rooms away"],
  [LAST_SWITCH, "Forgotten on leaving the room"],
];
const NUMBERED: Partial<Record<Kind, number>> = {switch: LAST_SWITCH, chest: 64, taken: 128};

const actors: Record<string, string> = table.actors;
const sources = Object.fromEntries(
  Object.entries(table.settings as unknown as Record<string, unknown[][]>).map(([source, rows]) => [
    source,
    rows.map(
      ([label, kind, word, shift, bits, choices = []]) => ({label, kind, word, shift, bits, choices}) as Setting,
    ),
  ]),
);

const liveWords: Record<string, Partial<Record<Word, string>>> = table.live;

export const ITEMS: Record<string, string> = itemTable;
export const ITEM_OPTIONS = Object.entries(ITEMS)
  .sort(([a], [b]) => Number(a) - Number(b))
  .map(([key, title]) => ({key, title}));

export const settingsOf = (name: string): Setting[] => sources[actors[name] ?? ""] ?? [];
const {waits, triggers}: Record<"waits" | "triggers", Record<string, number>> = table.switches;

function switchIn(places: Record<string, number>, object: Values): number | null {
  const source = actors[object.name] ?? "";
  const setting = sources[source]?.[places[source]];
  if (setting === undefined) return null;
  const number = readSetting(setting, object);
  return number === unsetOf(setting) ? null : number;
}

export const awaitedSwitch = (object: Values) => switchIn(waits, object);
export const triggeredSwitch = (object: Values) => switchIn(triggers, object);

export const unsetOf = ({bits}: Setting) => 2 ** bits - 1;

export const isSet = (setting: Setting, value: number) => value !== unsetOf(setting) || setting.kind === "chest";

const bitsIn = ({shift, bits}: Setting, whole: number) => (whole >>> shift) & (2 ** bits - 1);

function withBits(setting: Setting, whole: number, value: number): number {
  const mask = unsetOf(setting) << setting.shift;
  return (whole & ~mask) | ((value << setting.shift) & mask);
}

export function readSetting(setting: Setting, {params, angle}: Values): number {
  const {word} = setting;
  return bitsIn(setting, word === "params" ? parseInt(params, 16) : angle[AXIS[word]] & 0xffff);
}

const liveFieldOf = ({word}: Setting, name: string) => liveWords[actors[name] ?? ""]?.[word];

export function readLive(setting: Setting, name: string, fields: LiveFields | null): number | null {
  const field = liveFieldOf(setting, name);
  const found = fields?.values.find((one) => one.name === field);
  return found === undefined ? null : bitsIn(setting, Number(found.value));
}

export function writeLive(setting: Setting, name: string, fields: LiveFields | null, value: number): Command | null {
  const field = liveFieldOf(setting, name);
  const found = fields?.values.find((one) => one.name === field);
  if (found === undefined) return null;
  const whole = withBits(setting, Number(found.value), value) & 0xffff;
  return {type: "setField", name: found.name, value: String(whole)};
}

export function writeSetting(setting: Setting, {params, angle}: Values, value: number): Edit {
  const {word} = setting;
  const place = (whole: number) => withBits(setting, whole, value);
  if (word === "params") {
    return {params: (place(parseInt(params, 16)) >>> 0).toString(16).padStart(8, "0")};
  }
  const next: Triple = [...angle];
  next[AXIS[word]] = (place(next[AXIS[word]]) << 16) >> 16;
  return {angle: next};
}

export const isNumbered = ({kind}: Setting) => kind in NUMBERED;

export function lifeOf({kind}: Setting, value: number): string | null {
  if (kind !== "switch") return null;
  return SWITCH_LIVES.find(([end]) => value < end)?.[1] ?? "The game has no switch with this number";
}

const numbersOf = (object: Values, wanted: Kind) =>
  settingsOf(object.name)
    .filter(({kind}) => kind === wanted)
    .map((setting) => readSetting(setting, object));

export const sharedWith = (objects: ListedObject[], {id, room}: ListedObject, {kind}: Setting, value: number) =>
  objects.filter((other) => other.id !== id && other.room === room && numbersOf(other, kind).includes(value));

export function freeNumber(objects: ListedObject[], {kind}: Setting): number | null {
  const used = new Set(objects.flatMap((object) => numbersOf(object, kind)));
  for (let value = 0; value < (NUMBERED[kind] ?? 0); value++) {
    if (!used.has(value)) return value;
  }
  return null;
}
