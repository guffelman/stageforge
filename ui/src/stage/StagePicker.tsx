import {useMemo, useState} from "react";

import {matcher} from "../controls/filter";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import Popover from "../controls/Popover";
import Search from "../controls/Search";
import {stageTitle} from "../courage";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {useOpenPlace} from "./PlacePanel";

const LIST_HEIGHT = 380;
const PLACES = [
  {title: "Outdoors", start: "F_"},
  {title: "Dungeons", start: "D_MN"},
  {title: "Caves", start: "D_SB"},
  {title: "Interiors", start: "R_"},
];

type StageRow = {key: string; heading: string} | {key: string; stage: string; title: string; note: string};

export function useStageGroups() {
  const {names, own} = useLatest("stages");
  const {stages: inMod} = useLatest("project");
  return useMemo(() => ({own, changed: inMod.filter((stage) => !own.includes(stage) && names.includes(stage)), names}), [names, own, inMod]);
}

function rowsOf(title: string, stages: string[], note = ""): StageRow[] {
  if (stages.length === 0) return [];
  return [{key: `heading ${title}`, heading: title}, ...stages.map((stage) => ({key: `${title} ${stage}`, stage, title: stageTitle(stage), note: note || stage}))];
}

export default function StagePicker({send}: {send: Send}) {
  const {stage: current} = useLatest("scene");
  const {own, changed, names} = useStageGroups();
  const {places} = useLatest("stages");
  const {parts, frameworks, framework} = useLatest("play");
  const place = useOpenPlace();
  const hasPlaces = parts.includes("worlds");
  const [open, setOpen] = useState(false);
  const [words, setWords] = useState("");
  const rows = useMemo(() => {
    const matches = matcher(words);
    if (hasPlaces) {
      const shown = places.filter(({title}) => matches(title));
      const game = frameworks.find(({id}) => id === framework);
      return [
        {key: "heading", heading: `Places of ${game?.title}`},
        ...shown.map(({stage, title, objects}): StageRow => ({key: stage, stage, title, note: `${objects} objects`})),
      ];
    }
    const found = (stages: string[]) => stages.filter((stage) => matches(`${stageTitle(stage)} ${stage}`));
    return [
      ...rowsOf("Your stages", found(own), "yours"),
      ...rowsOf("Game stages you changed", found(changed), "changed"),
      ...PLACES.flatMap(({title, start}) => rowsOf(title, found(names.filter((stage) => stage.startsWith(start) && !changed.includes(stage))))),
    ];
  }, [own, changed, names, places, hasPlaces, frameworks, framework, words]);
  const isOwn = own.includes(current);
  const close = () => {
    setOpen(false);
    setWords("");
  };
  return (
    <div className="stage-picker">
      <button className={open ? "tool-text open" : "tool-text"} onClick={() => setOpen(!open)}>
        <Icon name="stage" size={16} color={COLORS.stage} />
        <span className="stage-name">{current === "" ? "Open a stage" : place?.title ?? stageTitle(current)}</span>
        {current !== "" && !isOwn && place === undefined && stageTitle(current) !== current && <span className="code">{current}</span>}
        <Icon name="closed" size={9} color={COLORS.quiet} />
      </button>
      {open && (
        <Popover className="menu-items stages" onClose={close}>
          <Search hint={hasPlaces ? `Search ${places.length} places` : `Search ${own.length + names.length} stages`} value={words} onChange={setWords} />
          <List items={rows} height={LIST_HEIGHT} keyOf={({key}) => key}>
            {(row) =>
              "heading" in row ? (
                <div className="line stage-heading">{row.heading}</div>
              ) : (
                <div
                  className={row.stage === current ? "line chosen" : "line"}
                  style={{paddingLeft: 10}}
                  onClick={() => {
                    close();
                    send({type: "open", stage: row.stage});
                  }}
                >
                  <Icon name="stage" size={13} color={COLORS.stage} />
                  <span className="line-name">{row.title}</span>
                  <div className="grow" />
                  <span className="quiet">{row.note}</span>
                </div>
              )
            }
          </List>
          {!hasPlaces && (
            <button
              className="action"
              onClick={() => {
                close();
                send({type: "create"});
              }}
            >
              <Icon name="add" size={11} />
              <span>New stage</span>
            </button>
          )}
        </Popover>
      )}
    </div>
  );
}
