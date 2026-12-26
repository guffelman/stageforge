import {actorTitle, fileTitle} from "./names";
import type {Cost, Profile} from "./protocol";

export interface Bar {
  name: string;
  milliseconds: number;
  slowest: number | null;
}

const HISTORY = 60;
const SECOND = 1000;

export const addProfile = (history: Profile[], next: Profile) => [...history, next].slice(-HISTORY);

export const frameTime = ({seconds, frames}: Profile) => (seconds / frames) * SECOND;

const partTime = (profile: Profile, name: string) =>
  ((profile.parts.find((part) => part.name === name)?.seconds ?? 0) / profile.frames) * SECOND;

export const gameTime = (profile: Profile) => partTime(profile, "step") + partTime(profile, "draw");

export function partsOf(profile: Profile): Bar[] {
  const took = (name: string) => partTime(profile, name);
  const [move, pose, sound, step, draw] = [took("move"), took("pose"), took("sound"), took("step"), took("draw")];
  const bars = [
    {name: "Actors move", milliseconds: move},
    {name: "Actors get ready to be drawn", milliseconds: pose},
    {name: "Sound", milliseconds: sound},
    {name: "Rest of the game", milliseconds: step - move - pose - sound},
    {name: "Drawing", milliseconds: draw},
  ];
  return bars.map((bar) => ({...bar, milliseconds: Math.max(0, bar.milliseconds), slowest: null}));
}

const barsOf = (costs: Cost[], profile: Profile, titleOf: (name: string) => string): Bar[] =>
  costs.map(({name, seconds, slowest}) => ({
    name: titleOf(name),
    milliseconds: (seconds / profile.frames) * SECOND,
    slowest: slowest * SECOND,
  }));

export const actorBars = (profile: Profile) => barsOf(profile.actors, profile, actorTitle);
export const scriptBars = (profile: Profile) => barsOf(profile.scripts, profile, fileTitle);
