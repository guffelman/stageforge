import {useMemo, useState} from "react";

import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import type {Rows} from "../controls/rows";
import Search from "../controls/Search";
import Segments from "../controls/Segments";
import TileGrid, {type Tile} from "../controls/TileGrid";
import {useAssetDrag} from "../assets/useAssetDrag";
import {usePages} from "../state/pages";
import type {AssetRow, FacetName, FacetRow, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {countOf, lookOf, pictureOf, sizeText} from "./looks";
import WorldAssetDetails from "./WorldAssetDetails";

const FACETS_WIDTH = 240;
const DETAILS_WIDTH = 260;
const FACETS_HEAD = 66;
const HEAD = 36;
const READY = 2;
const NO_CHOICE: Record<FacetName, FacetRow | null> = {kind: null, area: null, tag: null};
const FACETS: {key: FacetName; title: string}[] = [
  {key: "kind", title: "Kinds"},
  {key: "area", title: "Areas"},
  {key: "tag", title: "Tags"},
];
const FACET_ICONS = {kind: undefined, area: "area", tag: "filter"} as const;

interface AssetTile extends Tile {
  row: AssetRow;
}

function tileOf(row: AssetRow, drawn: ReadonlySet<string>): AssetTile {
  const {model, title, kind, size, picture, state} = row;
  const isDrawn = state === READY || drawn.has(picture);
  return {
    key: model,
    title,
    note: [kind?.title ?? "", sizeText(size)].filter((part) => part !== "").join(", "),
    ...lookOf(kind?.icon),
    picture: isDrawn ? pictureOf(picture) : null,
    row,
  };
}

interface FacetsProps {
  height: number;
  chosen: Record<FacetName, FacetRow | null>;
  onChoose: (of: FacetName, row: FacetRow | null) => void;
  send: Send;
}

function FacetList({height, chosen, onChoose, send}: FacetsProps) {
  const [of, setOf] = useState<FacetName>("kind");
  const [words, setWords] = useState("");
  const rows = usePages("facets", {of, words}, send);
  return (
    <div className="browser-tree" style={{width: FACETS_WIDTH}}>
      <div className="facets-head">
        <Segments
          options={FACETS}
          value={of}
          onPick={(next) => {
            setOf(next);
            setWords("");
          }}
        />
        <Search hint={`Search ${of}s`} value={words} onChange={setWords} />
      </div>
      <List key={of} items={rows} height={height - FACETS_HEAD} keyOf={({name}) => name}>
        {(row) => {
          const isOn = chosen[of]?.name === row.name;
          const {icon, color} = lookOf(row.icon === "" ? FACET_ICONS[of] : row.icon);
          return (
            <div className={isOn ? "line chosen facet" : "line facet"} onClick={() => onChoose(of, isOn ? null : row)}>
              <Icon name={icon} size={13} color={of === "kind" ? color : COLORS.quiet} />
              <span className="line-name">{row.title}</span>
              <div className="grow" />
              <span className="tree-count">{row.count.toLocaleString()}</span>
            </div>
          );
        }}
      </List>
    </div>
  );
}

export default function WorldAssets({width, height, send}: PanelProps) {
  const {models} = useLatest("world");
  const drawn = useLatest("drawn");
  const [words, setWords] = useState("");
  const [chosen, setChosen] = useState(NO_CHOICE);
  const [picked, setPicked] = useState<AssetRow | null>(null);
  const {held, grab} = useAssetDrag(send);
  const query = {words, kind: chosen.kind?.name ?? "", area: chosen.area?.name ?? "", tag: chosen.tag?.name ?? ""};
  const rows = usePages("assets", query, send);
  const tiles = useMemo(
    (): Rows<AssetTile> => ({
      ...rows,
      at: (index) => {
        const row = rows.at(index);
        return row && tileOf(row, drawn);
      },
    }),
    [rows, drawn],
  );
  const choose = (of: FacetName, row: FacetRow | null) => setChosen({...chosen, [of]: row});
  const gridWidth = width - FACETS_WIDTH - (picked === null ? 0 : DETAILS_WIDTH);
  return (
    <div className="browser">
      <FacetList height={height} chosen={chosen} onChoose={choose} send={send} />
      <div className="column" style={{width: gridWidth}}>
        <div className="world-assets-head">
          <div className="grow">
            <Search hint={`Search ${countOf(models, "model")} of this world`} value={words} onChange={setWords} />
          </div>
          {FACETS.flatMap(({key}) => {
            const row = chosen[key];
            return row === null
              ? []
              : [
                  <div key={key} className="chip on" onClick={() => choose(key, null)}>
                    <span>{row.title}</span>
                    <Icon name="close" size={8} color={COLORS.white} />
                  </div>,
                ];
          })}
          {rows.ready && <span className="quiet">{`${rows.total.toLocaleString()} found`}</span>}
        </div>
        <TileGrid
          key={JSON.stringify(query)}
          tiles={tiles}
          marked={picked?.model ?? null}
          current=""
          tall
          width={gridWidth}
          height={height - HEAD}
          empty={<Empty icon="box" text={rows.ready ? "Nothing here matches" : "Reading the models of this world"} height={height - HEAD} />}
          onPick={({row}) => setPicked(row)}
          onGrab={({row}, event) =>
            row.readable && grab({title: row.title, actions: [{command: {type: "addProp", model: row.model}, places: true}]}, event)
          }
          onUse={({row}) => row.readable && send({type: "addProp", model: row.model})}
        />
      </div>
      {held !== null && <div className="tip" style={{left: held.x, top: held.y}}>{held.title}</div>}
      {picked !== null && (
        <WorldAssetDetails key={picked.model} asset={picked} width={DETAILS_WIDTH} height={height} onClose={() => setPicked(null)} send={send} />
      )}
    </div>
  );
}
