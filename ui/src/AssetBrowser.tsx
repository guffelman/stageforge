import {useEffect, useMemo, useState} from "react";

import Icon, {COLORS} from "./Icon";
import {withCode} from "./names";
import type {Actor, Piece, Places, Send, Tab} from "./protocol";
import Search from "./Search";
import {tilesOf, type Tile} from "./tiles";
import {Tip, useTip} from "./Tip";

export const TABS: {key: Tab; title: string; hint: string}[] = [
  {key: "stages", title: "Stages", hint: "stages"},
  {key: "basics", title: "Basics", hint: "basics, click one to place it"},
  {key: "pieces", title: "Pieces", hint: "pieces, click one to place it in your stage"},
  {key: "actors", title: "Actors", hint: "actors, click one to place it"},
];

interface Props {
  tab: Tab;
  stage: string;
  places: Places;
  actors: Actor[];
  pieces: Piece[];
  width: number;
  height: number;
  send: Send;
}

const TILE_WIDTH = 134;
const TILE_HEIGHT = 74;
const SEARCH_HEIGHT = 34;

function TileFace({tile, send}: {tile: Tile; send: Send}) {
  const {title, note, icon, color, picture, onRemove} = tile;
  return (
    <>
      {picture ? <img className="tile-picture" src={picture} /> : <Icon name={icon} size={24} color={color} />}
      <span className="tile-name">{title}</span>
      {!picture && <span className="quiet">{note}</span>}
      {onRemove !== undefined && (
        <button
          className="tile-remove"
          onClick={(event) => {
            event.stopPropagation();
            send(onRemove);
          }}
        >
          <Icon name="remove" size={11} color={COLORS.quiet} />
        </button>
      )}
    </>
  );
}

export default function AssetBrowser({tab, stage, places, actors, pieces, width, height, send}: Props) {
  const [search, setSearch] = useState("");
  const [top, setTop] = useState(0);
  const {tip, tipProps, hide} = useTip();
  useEffect(() => setTop(0), [tab]);
  const all = useMemo(() => tilesOf(tab, places, actors, pieces), [tab, places, actors, pieces]);
  const tiles = useMemo(() => {
    const words = search.trim().toLowerCase();
    return all.filter(({name, title}) => `${name} ${title}`.toLowerCase().includes(words));
  }, [all, search]);

  const across = Math.max(1, Math.floor((width - 16) / TILE_WIDTH));
  const firstRow = Math.max(0, Math.floor(top / TILE_HEIGHT) - 1);
  const lastRow = Math.ceil((top + height) / TILE_HEIGHT) + 1;
  const shown = tiles.slice(firstRow * across, lastRow * across);
  const hint = `Search ${all.length} ${TABS.find(({key}) => key === tab)?.hint ?? ""}`;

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
          {shown.map((tile, index) => {
            const at = firstRow * across + index;
            return (
              <div
                key={tile.name}
                {...tipProps(withCode(tile.title, tile.name))}
                className={tab === "stages" && tile.name === stage ? "tile current" : "tile"}
                style={{left: 8 + (at % across) * TILE_WIDTH, top: Math.floor(at / across) * TILE_HEIGHT}}
                onClick={() => send(tile.command)}
              >
                <TileFace tile={tile} send={send} />
              </div>
            );
          })}
        </div>
      </div>
      <Tip tip={tip} />
    </div>
  );
}
