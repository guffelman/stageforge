import {useMemo, useState} from "react";

import {matcher} from "../controls/filter";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import Popover from "../controls/Popover";
import Search from "../controls/Search";
import {stageGroupsOf, stageTitle} from "../courage";
import type {Place, Send} from "../state/protocol";
import DiscNotice from "../project/DiscNotice";
import {useMissingDisc} from "../project/useMissingDisc";
import {showStages, useLatest} from "../state/store";
import AreaTree from "../world/AreaTree";
import {useOpenPlace} from "./PlacePanel";
import {usePlaceWord} from "./placeWord";

const LIST_HEIGHT = 380;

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

function placeRows(places: Place[]): StageRow[] {
  const row = ({stage, title, objects}: Place): StageRow => ({key: stage, stage, title, note: `${objects.toLocaleString()} objects`});
  return [...Map.groupBy(places, ({group}) => group)].flatMap(([group, own]) => {
    const heading = group === "" ? [] : [{key: `heading ${group}`, heading: group}];
    return [...heading, ...own.map(row)];
  });
}

export default function StagePicker({send}: {send: Send}) {
  const {stage: current} = useLatest("scene");
  const {own, changed, names} = useStageGroups();
  const {places} = useLatest("stages");
  const {stages: changedPlaces} = useLatest("project");
  const {parts} = useLatest("play");
  const word = usePlaceWord();
  const place = useOpenPlace();
  const {areas} = useLatest("areas");
  const {area: here} = useLatest("eye");
  const hasPlaces = parts.includes("worlds");
  const offered = useMemo(
    () => places.filter(({stage, inWorld}) => !inWorld || stage === current || changedPlaces.includes(stage)),
    [places, current, changedPlaces],
  );
  const open = useLatest("stagesShown");
  const [words, setWords] = useState("");
  const rows = useMemo(() => {
    const matches = matcher(words);
    if (hasPlaces) return placeRows(offered.filter(({title, group}) => matches(`${title} ${group}`)));
    const found = (stages: string[]) => stages.filter((stage) => matches(`${stageTitle(stage)} ${stage}`));
    return [
      ...rowsOf(`Your ${word.many}`, found(own), "yours"),
      ...rowsOf(`Game ${word.many} you changed`, found(changed), "changed"),
      ...stageGroupsOf(found(names.filter((stage) => !changed.includes(stage)))).flatMap(({title, stages}) => rowsOf(title, stages)),
    ];
  }, [own, changed, names, offered, hasPlaces, word, words]);
  const isOwn = own.includes(current);
  const noDisc = useMissingDisc();
  const hasAreas = areas.length > 0;
  const [byFile, setByFile] = useState(false);
  const close = () => {
    showStages(false);
    setWords("");
  };
  return (
    <div className="stage-picker">
      <button className={open ? "tool-text open" : "tool-text"} onClick={() => showStages(!open)}>
        <Icon name="stage" size={16} color={COLORS.stage} />
        <span className="stage-name">{current === "" ? `Open ${word.a}` : hasAreas && here !== "" ? here : place?.title ?? stageTitle(current)}</span>
        {current !== "" && !isOwn && place === undefined && stageTitle(current) !== current && <span className="code">{current}</span>}
        <Icon name="closed" size={9} color={COLORS.quiet} />
      </button>
      {open && (
        <Popover className="menu-items stages" onClose={close}>
          {noDisc !== undefined && <DiscNotice disc={noDisc} send={send} />}
          {hasAreas && (
            <div className="jump-groups">
              <div className={byFile ? "chip" : "chip on"} onClick={() => setByFile(false)}><span>Areas</span></div>
              <div className={byFile ? "chip on" : "chip"} onClick={() => setByFile(true)}><span>Map files</span></div>
            </div>
          )}
          {hasAreas && !byFile && <AreaTree height={LIST_HEIGHT} send={send} />}
          {(!hasAreas || byFile) && <Search hint={`Search ${hasPlaces ? offered.length : own.length + names.length} ${word.many}`} value={words} focused onChange={setWords} />}
          {(!hasAreas || byFile) && <List items={rows} height={LIST_HEIGHT} keyOf={({key}) => key}>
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
          </List>}
          {!hasPlaces && (
            <button
              className="action"
              onClick={() => {
                close();
                send({type: "create"});
              }}
            >
              <Icon name="add" size={11} />
              <span>{`New ${word.one}`}</span>
            </button>
          )}
        </Popover>
      )}
    </div>
  );
}
