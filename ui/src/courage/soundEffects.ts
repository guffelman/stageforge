import table from "../../game/sound_effects.json";
import type {OptionValue} from "../state/protocol";
import {useLatest} from "../state/store";

export interface SoundEffect {
  code: string;
  title: string;
  number: number;
  kind: string;
  repeats: boolean;
}

export const SOUND_GROUPS: Record<string, string> = {
  menu: "Menus and signals",
  link: "Link and his gear",
  link_voice: "Voice of Link",
  steps: "Footsteps",
  hits: "Hits",
  objects: "Objects and doors",
  enemies: "Enemies",
  characters: "Characters and animals",
  voices: "Voices of characters",
  surroundings: "Wind, rain and water",
};

const GAME_SOUND = "game/";
export const OWN_SOUND = "own/";

export const SOUND_EFFECTS: SoundEffect[] = table;
const byNumber = new Map(SOUND_EFFECTS.map((sound) => [sound.number, sound]));
const GAME_OPTIONS = SOUND_EFFECTS.map(({number, title, code}) => ({key: String(number), title, note: code}));

export const gameSoundName = (number: number) => `${GAME_SOUND}${number}`;
export const isOwnSound = (name: string) => name.startsWith(OWN_SOUND);
export const isMusic = (name: string) => !isOwnSound(name) && !name.startsWith(GAME_SOUND);
export const isGameSound = (value: OptionValue) => byNumber.has(Number(value)) && value !== "";
export const soundKey = (name: string) => name.slice(name.indexOf("/") + 1);
export const gameSoundOf = (name: string) => (name.startsWith(GAME_SOUND) ? byNumber.get(Number(soundKey(name))) : undefined);

export function useSoundOptions() {
  const {changed} = useLatest("sound");
  const own = changed.filter(isOwnSound).map(soundKey);
  return [...own.map((key) => ({key, title: key, note: "yours"})), ...GAME_OPTIONS];
}
