import {useMemo} from "react";
import type {Pack} from "luauflow/editor";

import {useLatest} from "../state/store";
import {stageTitle} from "./names";
import {OWN_SOUND, SOUND_EFFECTS, SOUND_GROUPS} from "./soundEffects";

const MINE = "Made by you";
const GAME_SOUNDS = SOUND_EFFECTS.map(({number, title, kind}) => ({code: String(number), title, group: SOUND_GROUPS[kind] ?? kind}));
const choice = (code: string, title: string) => ({code: JSON.stringify(code), title, group: MINE});

export function useOwnNames(): Pack["choices"] {
  const {items} = useLatest("items");
  const {missions} = useLatest("missions");
  const {names: sounds} = useLatest("sounds");
  const {own: stages} = useLatest("stages");
  return useMemo(
    () => ({
      ownItem: items.map(({key, name}) => choice(key, name)),
      mission: missions.map(({key, name}) => choice(key, name)),
      sound: sounds.filter((name) => name.startsWith(OWN_SOUND)).map((name) => choice(name.slice(OWN_SOUND.length), name.slice(OWN_SOUND.length))).concat(GAME_SOUNDS),
      place: stages.map((stage) => choice(stage, stageTitle(stage))),
    }),
    [items, missions, sounds, stages],
  );
}
