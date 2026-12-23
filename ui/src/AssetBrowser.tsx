import {useEffect, useMemo, useState} from "react";

import Icon, {COLORS} from "./Icon";
import {actorTitle, stageTitle, withCode} from "./names";
import type {Actor, Send} from "./protocol";
import Search from "./Search";
import {Tip, useTip} from "./Tip";

export type Tab = "stages" | "actors";

interface Props {
  tab: Tab;
  stage: string;
  stages: string[];
  own: string[];
  actors: Actor[];
  width: number;
  height: number;
  send: Send;
  onOpen: (stage: string) => void;
}

const TILE_WIDTH = 134;
const TILE_HEIGHT = 74;
const SEARCH_HEIGHT = 34;

interface Tile {
  name: string;
  title: string;
  note: string;
}

export default function AssetBrowser({tab, stage, stages, own, actors, width, height, send, onOpen}: Props) {
  const onStages = tab === "stages";
  const [search, setSearch] = useState("");
  const [top, setTop] = useState(0);
  const {tip, tipProps, hide} = useTip();
  useEffect(() => setTop(0), [tab]);
  const tiles = useMemo<Tile[]>(() => {
    const words = search.trim().toLowerCase();
    const customTiles = own.map((name) => ({name, title: name, note: "yours"}));
    const stageTiles = stages.map((name) => ({name, title: stageTitle(name), note: name}));
    const actorTiles = actors.map(({name, uses}) => ({
      name,
      title: actorTitle(name),
      note: uses > 0 ? `${name}, ${uses}x` : name,
    }));
    const all = onStages ? [...customTiles, ...stageTiles] : actorTiles;
    return all.filter(({name, title}) => `${name} ${title}`.toLowerCase().includes(words));
  }, [onStages, stages, own, actors, search]);

  const across = Math.max(1, Math.floor((width - 16) / TILE_WIDTH));
  const firstRow = Math.max(0, Math.floor(top / TILE_HEIGHT) - 1);
  const lastRow = Math.ceil((top + height) / TILE_HEIGHT) + 1;
  const shown = tiles.slice(firstRow * across, lastRow * across);

  const hint = onStages
    ? `Search ${stages.length + own.length} stages`
    : `Search ${actors.length} actors, click one to place it`;

  return (
    <div className="column">
      <Search hint={hint} value={search} onChange={setSearch} />
      <div
        key={tab}
        className="list"
        style={{height: height - SEARCH_HEIGHT}}
        onScroll={(event) => {
          hide();
          setTop(event.scrollTop);
        }}
      >
        <div style={{height: Math.ceil(tiles.length / across) * TILE_HEIGHT, position: "relative", flexShrink: 0}}>
          {shown.map(({name, title, note}, index) => {
            const at = firstRow * across + index;
            return (
              <div
                key={name}
                {...tipProps(withCode(title, name))}
                className={onStages && name === stage ? "tile current" : "tile"}
                style={{left: 8 + (at % across) * TILE_WIDTH, top: Math.floor(at / across) * TILE_HEIGHT}}
                onClick={() => (onStages ? onOpen(name) : send({type: "add", name}))}
              >
                <Icon name={onStages ? "stage" : "actor"} size={24} color={onStages ? COLORS.stage : COLORS.actor} />
                <span className="tile-name">{title}</span>
                <span className="quiet">{note}</span>
              </div>
            );
          })}
        </div>
      </div>
      <Tip tip={tip} />
    </div>
  );
}
