import table from "../../game/effects.json";
import type {ListedObject, OwnEffect} from "../state/protocol";

export interface Effect {
  code: string;
  title: string;
  kind: string;
  loops: boolean;
  parts: number[];
}

export const EFFECT_ACTOR = "SmkEmt";
const EFFECT_BITS = 0xffff;

export const EFFECT_KINDS: Record<string, string> = {
  fire: "Fire and sparks",
  water: "Water",
  smoke: "Smoke, fog and sand",
  light: "Light and magic",
  cold: "Ice and snow",
  nature: "Wind and leaves",
  electric: "Electricity",
  breaking: "Breaking things",
  hits: "Hits and attacks",
  other: "Others",
};

export const EFFECTS: Effect[] = table;
export const effectNumber = ({parts}: Effect) => parts[0] ?? 0;

const byNumber = new Map(EFFECTS.map((effect) => [effectNumber(effect), effect]));

export const placedEffect = ({params}: ListedObject) => parseInt(params, 16) & EFFECT_BITS;
export const effectTitle = (object: ListedObject) => byNumber.get(placedEffect(object))?.title;
export const EFFECT_OPTIONS = EFFECTS.map((effect) => ({key: String(effectNumber(effect)), title: effect.title}));

export const EFFECTS_TAB = "effects";
export const effectPlace = (number: number) => `${EFFECTS_TAB}/${number}`;

const FIRST_OWN = 0x9000;
const OWN_STEP = 16;
const MOST_OWN = 256;
const CAMPFIRE = 0x8204;
const LAST_OWN = FIRST_OWN + OWN_STEP * (MOST_OWN - 1);

export const isOwnEffect = (number: number) => number >= FIRST_OWN && number <= LAST_OWN;

export function newEffect(effects: OwnEffect[], name: string): OwnEffect | null {
  const numbers = Array.from({length: MOST_OWN}, (_, at) => FIRST_OWN + at * OWN_STEP);
  const number = numbers.find((free) => effects.every((effect) => effect.number !== free));
  if (number === undefined) return null;
  return {number, name, from: CAMPFIRE, color: "", picture: "", size: 1, amount: 1, speed: 1, life: 1, area: 1};
}
