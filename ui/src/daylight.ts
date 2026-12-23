import table from "../../data/skies.json";
import type {DayPart} from "./protocol";

export const SKIES: {title: string; parts: DayPart[]}[] = table;

const DAWN = 5.5;
const DAY: {title: string; hour: number; until: number}[] = [
  {title: "Dawn", hour: 6, until: 6.5},
  {title: "Morning", hour: 7, until: 8},
  {title: "Day", hour: 12, until: 16.5},
  {title: "Evening", hour: 17.5, until: 18.5},
  {title: "Dusk", hour: 19, until: 19.5},
];

export const DAY_PARTS = [...DAY, {title: "Night", hour: 0}];

const LAST_START = 0.9;

export function fogUntil({fogStart, fogEnd}: DayPart, end: number) {
  const start = fogStart > 0 && fogEnd > 0 ? Math.min(fogStart / fogEnd, LAST_START) * end : Math.min(fogStart, 0);
  return {fogStart: start, fogEnd: end};
}

export function partAt(hour: number): number {
  const found = DAY.findIndex(({until}) => hour < until);
  return hour < DAWN || found < 0 ? DAY.length : found;
}
