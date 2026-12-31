import {useState} from "react";

import Icon, {COLORS, iconNamed, type IconName} from "../controls/Icon";
import List from "../controls/List";
import Search from "../controls/Search";
import {usePages} from "../state/pages";
import type {AreaRow, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {colorOf} from "./looks";

const INDENT = 14;

const LOOKS: Record<AreaRow["type"], {icon: IconName; color: string}> = {
  world: {icon: "map", color: COLORS.stage},
  area: {icon: "area", color: COLORS.area},
  group: {icon: "folder", color: COLORS.quiet},
  spot: {icon: "arrival", color: COLORS.arrival},
  marker: {icon: "flag", color: COLORS.path},
};

function lookOf(row: AreaRow) {
  const usual = LOOKS[row.type];
  if (row.type !== "area") return usual;
  const color = row.color === undefined || row.color === null ? usual.color : colorOf(row.color);
  return {icon: iconNamed(row.icon, usual.icon), color};
}

function Line({row, chosen, send}: {row: AreaRow; chosen: boolean; send: Send}) {
  const {icon, color} = lookOf(row);
  const opens = "open" in row && (row.type !== "area" || row.more);
  const go = () => {
    switch (row.type) {
      case "area": return send({type: "selectArea", area: row.area, go: true});
      case "spot": return send({type: "goToSpot", spot: row.spot});
      case "marker": return send({type: "selectMarker", marker: row.marker, go: true});
      default: return send({type: "turnArea", key: row.key});
    }
  };
  return (
    <div className={chosen ? "line world-line chosen" : "line world-line"} onClick={go}>
      {Array.from({length: row.depth}, (_, level) => (
        <div key={level} className="tree-guide" style={{width: INDENT}} />
      ))}
      <div
        className="tree-turn"
        onClick={(event) => {
          if (!opens) return;
          event.stopPropagation();
          send({type: "turnArea", key: row.key});
        }}
      >
        {opens && "open" in row && <Icon name={row.open ? "closed" : "open"} size={9} color={COLORS.quiet} />}
      </div>
      <Icon name={icon} size={13} color={color} />
      <span className={row.depth < 2 ? "line-name strong" : "line-name"}>{row.title}</span>
      {row.note !== "" && <span className="quiet">{row.note}</span>}
      <div className="grow" />
      {"count" in row && row.count > 0 && <span className="tree-count">{row.count === 1 ? "1 spot" : `${row.count.toLocaleString()} spots`}</span>}
    </div>
  );
}

export default function AreaTree({height, send}: {height: number; send: Send}) {
  const [words, setWords] = useState("");
  const {area, row: shown} = useLatest("area");
  const rows = usePages("areas", {words}, send);
  return (
    <>
      <Search hint="Search areas, spots and markers" value={words} onChange={setWords} />
      <List items={rows} height={height} shown={shown ?? undefined} keyOf={({key}) => key}>
        {(row) => <Line row={row} chosen={row.type === "area" && row.area === area} send={send} />}
      </List>
      {rows.ready && rows.total < 2 && words !== "" && <span className="note">Nothing has this name</span>}
    </>
  );
}
