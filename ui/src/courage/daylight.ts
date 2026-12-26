import table from "../../../data/skies.json";
import music from "../../game/music_places.json";
import type {DayPart} from "../state/protocol";

export const SKIES: {title: string; parts: DayPart[]}[] = table;
export const MUSIC_PLACES = music;

export const DAY_PARTS = [
  {title: "Dawn", hour: 6},
  {title: "Morning", hour: 7},
  {title: "Day", hour: 12},
  {title: "Evening", hour: 17.5},
  {title: "Dusk", hour: 19},
  {title: "Night", hour: 0},
];

const LAST_START = 0.9;

export function fogUntil({fogStart, fogEnd}: DayPart, end: number) {
  const start = fogStart > 0 && fogEnd > 0 ? Math.min(fogStart / fogEnd, LAST_START) * end : Math.min(fogStart, 0);
  return {fogStart: start, fogEnd: end};
}
