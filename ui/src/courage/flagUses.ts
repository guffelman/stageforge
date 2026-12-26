import uses from "../../game/flag_uses.json";
import table from "../../game/story_flags.json";
import type {ListedObject} from "../state/protocol";
import {objectTitle} from "./names";
import {readSetting, settingsOf} from "./settings";

export interface FlagUse {
  title: string;
  object: number | null;
}

export type FlagUses = ReadonlyMap<number, FlagUse[]>;

const labels: number[] = uses.labels;
const stages: Record<string, number[]> = uses.stages;
const actors: Record<string, string> = uses.actors;
const sources = uses.sources as unknown as Record<string, [reads: number[], sets: number[]]>;

export const FLAGS = (table as [number, string, string, string][]).map(([flag, code, place, title]) => ({
  flag,
  code,
  place,
  title,
  words: `${code} ${place} ${title}`,
}));

const titles = new Map(FLAGS.map(({flag, place, title}) => [flag, `${place}: ${title}`]));

export const HELD_FLAGS = labels.flatMap((flag, number) => {
  const title = titles.get(flag);
  return title === undefined ? [] : [{key: String(number), title}];
});

export function flagsIn(stage: string, objects: ListedObject[]): FlagUses {
  const found = new Map<number, FlagUse[]>();
  const add = (flags: number[], title: string, object: number | null) => {
    for (const flag of flags) {
      const known = found.get(flag) ?? [];
      if (known.every((use) => use.title !== title)) found.set(flag, [...known, {title, object}]);
    }
  };
  add(stages[stage] ?? [], "Picks the version of the stage", null);
  for (const object of objects) {
    const name = objectTitle(object);
    const [reads, sets] = sources[actors[object.name] ?? ""] ?? [[], []];
    const held = settingsOf(object.name)
      .filter(({kind}) => kind === "story")
      .flatMap((setting) => labels[readSetting(setting, object)] ?? []);
    add([...reads, ...held], `${name} checks it`, object.id);
    add(sets, `${name} sets it`, object.id);
  }
  return found;
}
