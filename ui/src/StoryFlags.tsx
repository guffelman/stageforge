import {useMemo, useState} from "react";

import table from "../game/story_flags.json";
import {matcher} from "./filter";
import {isEventOn} from "./gameFlags";
import List from "./List";
import OnOff from "./OnOff";
import type {PanelProps} from "./panel";
import Search from "./Search";
import Segments from "./Segments";
import {useLatest} from "./store";

type Shown = "all" | "on" | "off";

const BAR_HEIGHT = 36;
const ROW = 30;
const SHOWN: {key: Shown; title: string}[] = [
  {key: "all", title: "All"},
  {key: "on", title: "On"},
  {key: "off", title: "Off"},
];
const FLAGS = (table as [number, string, string, string][]).map(([flag, code, place, title]) => ({
  flag,
  code,
  place,
  title,
  words: `${code} ${place} ${title}`,
}));

export default function StoryFlags({height, send}: PanelProps) {
  const {flags} = useLatest("flags");
  const [search, setSearch] = useState("");
  const [shown, setShown] = useState<Shown>("all");
  const rows = useMemo(() => {
    const matches = matcher(search);
    return FLAGS.filter(
      (row) => matches(row.words) && (shown === "all" || flags === null || isEventOn(flags, row.flag) === (shown === "on")),
    );
  }, [flags, search, shown]);

  return (
    <div className="column" style={{height}}>
      <div className="panel-bar">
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
            <span className="fact-code">{code}</span>
          </div>
        )}
      </List>
    </div>
  );
}
