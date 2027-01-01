import {useMemo} from "react";

import {findProblems, type Problem, scriptTitle} from "../courage";
import {useLatest} from "../state/store";
import {CHOOSE_DISC, discText} from "./DiscNotice";
import {useMissingDisc} from "./useMissingDisc";
import {useMissingGame} from "./useMissingGame";

function useGameProblem(): Problem[] {
  const missing = useMissingGame();
  return useMemo(() => (missing === undefined ? [] : [{title: missing.title, text: missing.reason}]), [missing]);
}

function useDiscProblem(): Problem[] {
  const disc = useMissingDisc();
  return useMemo(() => (disc === undefined ? [] : [{title: CHOOSE_DISC, text: discText(disc), place: "overview"}]), [disc]);
}

function useScriptProblems(): Problem[] {
  const {script} = useLatest("script");
  const {problems} = useLatest("scriptProblems");
  return useMemo(
    () => (script === null || script.shader ? [] : problems.map(({line, text}) => ({title: scriptTitle(script), text: `Line ${line}: ${text}`, place: "script"}))),
    [script, problems],
  );
}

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
  const errors = useLatest("scriptErrors");
  const {stage, objects, gone} = useLatest("scene");
  const {changed: sounds} = useLatest("sound");
  const files = useLatest("files");
  const game = useGameProblem();
  const disc = useDiscProblem();
  const script = useScriptProblems();
  return useMemo(
    () => [...disc, ...game, ...script, ...findProblems({talks, cutscenes, members, missions, effects, items, menu, clashes, waters, creatures, unbuilt, errors, own, known: [...own, ...names], stage, objects: [...objects, ...gone], files, sounds})],
    [disc, game, script, talks, cutscenes, members, missions, effects, items, menu, clashes, waters, creatures, unbuilt, errors, own, names, stage, objects, gone, files, sounds],
  );
}
