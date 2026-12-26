import {useMemo, useState} from "react";

import {matcher} from "../../controls/filter";
import List from "../../controls/List";
import OnOff from "../../controls/OnOff";
import type {PanelProps} from "../../controls/panel";
import Search from "../../controls/Search";
import Segments from "../../controls/Segments";
import {useLatest} from "../../state/store";
import {FLAGS, flagsIn, type FlagUse} from "../flagUses";
import {isEventOn} from "../gameFlags";

type Shown = "all" | "on" | "off";
type Reach = "game" | "scene";

const BAR_HEIGHT = 36;
const ROW = 30;
const SHOWN: {key: Shown; title: string}[] = [
  {key: "all", title: "All"},
  {key: "on", title: "On"},
  {key: "off", title: "Off"},
];
const REACHES: {key: Reach; title: string}[] = [
  {key: "game", title: "Whole game"},
  {key: "scene", title: "This scene"},
];

function Uses({uses, onPick}: {uses: FlagUse[]; onPick: (object: number) => void}) {
  const picked = uses.find(({object}) => object !== null)?.object ?? null;
  const more = uses.length > 1 ? ` and ${uses.length - 1} more` : "";
  return (
    <span className="fact-use clip" title={uses.map(({title}) => title).join(", ")} onClick={() => picked !== null && onPick(picked)}>
      {`${uses[0].title}${more}`}
    </span>
  );
}

export default function StoryFlags({height, send}: PanelProps) {
  const {flags} = useLatest("flags");
  const [search, setSearch] = useState("");
  const [shown, setShown] = useState<Shown>("all");
  const [reach, setReach] = useState<Reach>("game");
  const {stage, objects} = useLatest("scene");
  const uses = useMemo(() => (reach === "scene" ? flagsIn(stage, objects) : null), [reach, stage, objects]);
  const rows = useMemo(() => {
    const matches = matcher(search);
    const picksStage = ({flag}: {flag: number}) => Number(uses?.get(flag)?.[0].object === null);
    return FLAGS.filter(
      (row) =>
        matches(row.words) &&
        (uses === null || uses.has(row.flag)) &&
        (shown === "all" || flags === null || isEventOn(flags, row.flag) === (shown === "on")),
    ).sort((a, b) => picksStage(b) - picksStage(a));
  }, [flags, search, shown, uses]);

  return (
    <div className="column" style={{height}}>
      <div className="panel-bar">
        <Segments options={REACHES} value={reach} onPick={setReach} />
        {flags === null ? (
          <span className="quiet">Play the game to see and change these</span>
        ) : (
          <Segments options={SHOWN} value={shown} onPick={setShown} />
        )}
        <div className="grow" />
        <span className="quiet">{`${rows.length} of ${FLAGS.length}`}</span>
        <Search hint="Search the story" value={search} onChange={setSearch} />
      </div>
      <List items={rows} height={height - BAR_HEIGHT} row={ROW} keyOf={({code}) => code}>
        {({flag, code, place, title}) => (
          <div className="fact">
            {flags !== null && <OnOff on={isEventOn(flags, flag)} onChange={(on) => send({type: "setFlag", flag, on})} />}
            <span className="fact-place">{place}</span>
            <span className="fact-text">{title}</span>
            {uses !== null && <Uses uses={uses.get(flag) ?? []} onPick={(id) => send({type: "select", id, frame: true})} />}
            <span className="fact-code">{code}</span>
          </div>
        )}
      </List>
    </div>
  );
}
