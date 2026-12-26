import {useMemo} from "react";

import {stageTitle} from "./names";
import type {Option} from "./Picker";
import {useLatest} from "./store";

export function useStages(): Option[] {
  const {names, own} = useLatest("stages");
  return useMemo(
    () => [
      ...own.map((name) => ({key: name, title: name, note: "yours"})),
      ...names.map((name) => ({key: name, title: stageTitle(name), note: name})),
    ],
    [own, names],
  );
}
