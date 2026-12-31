import {useMemo} from "react";

import type {Option} from "../controls/Picker";
import {useLatest} from "../state/store";
import {stageTitle} from "./names";

export function useStages(): Option[] {
  const {names, own} = useLatest("stages");
  return useMemo(
    () => [
      ...own.map((name) => ({key: name, title: stageTitle(name), note: "yours"})),
      ...names.map((name) => ({key: name, title: stageTitle(name), note: name})),
    ],
    [own, names],
  );
}
