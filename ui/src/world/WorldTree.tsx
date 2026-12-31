import {useState} from "react";

import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import Search from "../controls/Search";
import {usePages} from "../state/pages";
import type {OutlineRow, SceneObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import ChangeLine from "./ChangeLine";
import {farAway, lookOf} from "./looks";

const HEAD = 36;
const INDENT = 14;

type Branch = Extract<OutlineRow, {open: boolean}>;
type Placed = Extract<OutlineRow, {object: string}>;

const keyOf = (row: OutlineRow) => {
  if ("key" in row) return row.key;
  return row.type === "change" ? `change ${row.id}` : `piece ${row.region} ${row.object}`;
};

function Turn({row, send}: {row: Branch; send: Send}) {
  const isLeaf = row.type === "item" && row.count < 2;
  return (
    <div
      className="tree-turn"
      onClick={(event) => {
        if (isLeaf) return;
        event.stopPropagation();
        send({type: "turnOutline", key: row.key});
      }}
    >
      {!isLeaf && <Icon name={row.open ? "closed" : "open"} size={9} color={COLORS.quiet} />}
    </div>
  );
}

function isChosen(row: Placed, prop: SceneObject["prop"], whole: string): boolean {
  if (whole !== "") return row.type === "item" && row.whole === whole;
  return prop !== null && row.region === prop.region && row.object === prop.id;
}

function Branches({row, send}: {row: Extract<OutlineRow, {type: "changes" | "group"}>; send: Send}) {
  const {icon, color} = row.type === "changes" ? ({icon: "edit", color: COLORS.path} as const) : lookOf(row.icon);
  return (
    <div className="line world-line" onClick={() => send({type: "turnOutline", key: row.key})}>
      <Turn row={row} send={send} />
      <Icon name={icon} size={13} color={color} />
      <span className="line-name strong">{row.title}</span>
      <div className="grow" />
      <span className="tree-count">{row.count.toLocaleString()}</span>
    </div>
  );
}

function PlacedLine({row, chosen, send}: {row: Placed; chosen: boolean; send: Send}) {
  const {region, object, title} = row;
  const isWhole = row.type === "item" && row.count > 1;
  const {icon, color} = isWhole ? ({icon: "house", color: COLORS.stage} as const) : lookOf(row.icon);
  const pick = (more: {add?: boolean; frame?: boolean}) => send({type: "pickRow", region, object, whole: isWhole, ...more});
  return (
    <div
      className={chosen ? "line world-line chosen" : "line world-line"}
      onClick={({shiftKey}) => pick({add: shiftKey})}
      onDoubleClick={() => pick({frame: true})}
    >
      {Array.from({length: row.type === "item" ? 1 : 2}, (_, level) => (
        <div key={level} className="tree-guide" style={{width: INDENT}} />
      ))}
      {row.type === "item" ? <Turn row={row} send={send} /> : <div className="tree-turn" />}
      <Icon name={icon} size={13} color={color} />
      <span className="line-name">{title}</span>
      {isWhole && <span className="quiet">{`${row.count.toLocaleString()} pieces`}</span>}
      <div className="grow" />
      {row.type === "item" && <span className="quiet">{farAway(row.distance)}</span>}
    </div>
  );
}

export default function WorldTree({height, send}: Pick<PanelProps, "height" | "send">) {
  const [words, setWords] = useState("");
  const {selected, selectedIds} = useLatest("state");
  const {row: revealed, whole} = useLatest("outlineRow");
  const rows = usePages("outline", {words}, send);
  return (
    <div className="column">
      <div className="world-tree-head">
        <Search hint="Search your changes and what is in view" value={words} onChange={setWords} />
      </div>
      {rows.total === 0 ? (
        <Empty icon="scene" text={words === "" ? "Nothing is in view here" : "Nothing in view has this name"} height={height - HEAD} />
      ) : (
        <List items={rows} height={height - HEAD} shown={revealed ?? undefined} keyOf={keyOf}>
          {(row) => {
            if (row.type === "changes" || row.type === "group") return <Branches row={row} send={send} />;
            if (row.type === "change") return <ChangeLine row={row} depth={1} chosen={selectedIds.includes(row.id)} send={send} />;
            return <PlacedLine row={row} chosen={isChosen(row, selected?.prop ?? null, whole)} send={send} />;
          }}
        </List>
      )}
    </div>
  );
}
