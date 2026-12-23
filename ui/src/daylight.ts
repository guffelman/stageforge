import table from "../../data/skies.json";
import type {DayPart} from "./protocol";

export const SKIES: {title: string; parts: DayPart[]}[] = table;

export const DAY_PARTS: {title: string; hour: number; until: number}[] = [
  {title: "Dawn", hour: 6, until: 6.5},
  {title: "Morning", hour: 7, until: 8},
  {title: "Day", hour: 12, until: 16.5},
  {title: "Evening", hour: 17.5, until: 18.5},
  {title: "Dusk", hour: 19, until: 19.5},
  {title: "Night", hour: 0, until: 24},
];

const DAWN = 5.5;
const NIGHT = DAY_PARTS.length - 1;

export const partAt = (hour: number) => (hour < DAWN ? NIGHT : DAY_PARTS.findIndex(({until}) => hour < until));
