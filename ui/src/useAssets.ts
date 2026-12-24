import {useMemo} from "react";

import type {Folder} from "./assets";
import {gameFolder} from "./gameAssets";
import {customFolder, scriptsFolder} from "./projectAssets";
import {useLatest} from "./store";

export function useAssets(): Folder[] {
  const {names: stages, own} = useLatest("stages");
  const {stages: inMod} = useLatest("project");
  const {actors} = useLatest("actors");
  const {pieces} = useLatest("pieces");
  const {files: models} = useLatest("models");
  const {changed: changedModels} = useLatest("model");
  const files = useLatest("files");
  const changed = useMemo(() => new Set(changedModels), [changedModels]);
  const scripted = useMemo(
    () => new Set(files.scripts.filter(({stage}) => stage === "").map(({name}) => name)),
    [files.scripts],
  );
  const game = useMemo(
    () => gameFolder({stages, inMod, actors, scripted, pieces, models, changed}),
    [stages, inMod, actors, scripted, pieces, models, changed],
  );
  const custom = useMemo(
    () => customFolder({own, inMod, pieces, models, changed, files}),
    [own, inMod, pieces, models, changed, files],
  );
  const scripts = useMemo(() => scriptsFolder(files.scripts), [files.scripts]);
  return useMemo(() => [game, custom, scripts], [game, custom, scripts]);
}
