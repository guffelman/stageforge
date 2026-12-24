import itemTable from "../game/items.json";
import table from "../game/actor_settings.json";
import {FIRST_ROOM_SWITCH, LAST_SWITCH} from "./gameFlags";
import type {Edit, ListedObject, Triple} from "./protocol";

type Word = "params" | "angleX" | "angleZ";
type Kind = "story" | "chest" | "taken" | "number" | "item" | "switch" | "path" | "event" | "distance" | "flag" | "choice";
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

export const ITEMS: Record<string, string> = itemTable;

export const settingsOf = (name: string): Setting[] => sources[actors[name] ?? ""] ?? [];
export const unsetOf = ({bits}: Setting) => 2 ** bits - 1;

export function readSetting({word, shift, bits}: Setting, {params, angle}: Values): number {
  const whole = word === "params" ? parseInt(params, 16) : angle[AXIS[word]] & 0xffff;
  return (whole >>> shift) & (2 ** bits - 1);
}

export function writeSetting(setting: Setting, {params, angle}: Values, value: number): Edit {
  const {word, shift} = setting;
  const mask = unsetOf(setting) << shift;
  const place = (whole: number) => (whole & ~mask) | ((value << shift) & mask);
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
