import {useMemo} from "react";

import {gameFolder} from "../courage";
import {usePlaceWord} from "../stage/placeWord";
import {useLatest} from "../state/store";
import type {Folder} from "./assets";
import {customFolder, packsFolder, scriptsFolder, shadersFolder} from "./projectAssets";

export function useAssets(): Folder[] {
  const {names: stages, own} = useLatest("stages");
  const {stages: inMod} = useLatest("project");
  const {actors} = useLatest("actors");
  const {pieces} = useLatest("pieces");
  const {files: models} = useLatest("models");
  const {changed: changedModels} = useLatest("model");
  const {names: sounds} = useLatest("sounds");
  const {changed: changedSounds} = useLatest("sound");
  const {effects} = useLatest("effects");
  const word = usePlaceWord();
  const files = useLatest("files");
  const changed = useMemo(() => new Set(changedModels), [changedModels]);
  const scripted = useMemo(
    () => new Set(files.scripts.filter(({stage}) => stage === "").map(({name}) => name)),
    [files.scripts],
  );
  const game = useMemo(
    () => gameFolder({stages, inMod, actors, scripted, pieces, models, changed, sounds, changedSounds}),
    [stages, inMod, actors, scripted, pieces, models, changed, sounds, changedSounds],
  );
  const custom = useMemo(
    () => customFolder({own, inMod, pieces, models, changed, files, changedSounds, effects, word}),
    [own, inMod, pieces, models, changed, files, changedSounds, effects, word],
  );
  const scripts = useMemo(() => scriptsFolder(files.scripts, word), [files.scripts, word]);
  const shaders = useMemo(() => shadersFolder(files.shaders), [files.shaders]);
  const packs = useMemo(() => packsFolder(files.packs), [files.packs]);
  return useMemo(() => [game, custom, scripts, shaders, packs], [game, custom, scripts, shaders, packs]);
}
