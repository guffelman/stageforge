import {useMemo} from "react";

import {findProblems} from "../courage";
import {useLatest} from "../state/store";

export function useProblems() {
  const {talks} = useLatest("talks");
  const {cutscenes} = useLatest("cutscenes");
  const {members} = useLatest("cast");
  const {missions} = useLatest("missions");
  const {effects} = useLatest("effects");
  const {items} = useLatest("items");
  const {menu} = useLatest("menu");
  const {clashes} = useLatest("clashes");
  const {waters} = useLatest("waters");
  const {problems: creatures} = useLatest("creatures");
  const {problems: unbuilt} = useLatest("unbuilt");
  const {own, names} = useLatest("stages");
  const {stage, objects} = useLatest("scene");
  const {changed: sounds} = useLatest("sound");
  const files = useLatest("files");
  return useMemo(
    () => findProblems({talks, cutscenes, members, missions, effects, items, menu, clashes, waters, creatures, unbuilt, own, known: [...own, ...names], stage, objects, files, sounds}),
    [talks, cutscenes, members, missions, effects, items, menu, clashes, waters, creatures, unbuilt, own, names, stage, objects, files, sounds],
  );
}
