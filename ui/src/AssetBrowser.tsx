import {useEffect, useMemo, useState} from "react";

import {basicTiles} from "./basics";
import type {Places} from "./ExitSection";
import Icon, {COLORS, type IconName} from "./Icon";
import {actorTitle, stageTitle, withCode} from "./names";
import type {Actor, Command, Send} from "./protocol";
import Search from "./Search";
import {Tip, useTip} from "./Tip";

export const TABS = [
  {key: "stages", title: "Stages", hint: "stages"},
  {key: "basics", title: "Basics", hint: "basics, click one to place it"},
  {key: "actors", title: "Actors", hint: "actors, click one to place it"},
] as const;

export type Tab = (typeof TABS)[number]["key"];

export interface Tile {
  name: string;
  title: string;
  note: string;
  icon: IconName;
  color: string;
  command: Command;
}

interface Props {
  tab: Tab;
  stage: string;
  places: Places;
  actors: Actor[];
  width: number;
  height: number;
  send: Send;
}

const TILE_WIDTH = 134;
const TILE_HEIGHT = 74;
const SEARCH_HEIGHT = 34;

function stageTiles({stages, own}: Places): Tile[] {
  const tile = (name: string, title: string, note: string): Tile => ({
    name,
    title,
    note,
    icon: "stage",
    color: COLORS.stage,
    command: {type: "open", stage: name},
  });
  return [
    ...own.map((name) => tile(name, name, "yours")),
    ...stages.map((name) => tile(name, stageTitle(name), name)),
  ];
}

function actorTiles(actors: Actor[]): Tile[] {
  return actors.map(({name, uses}) => ({
    name,
    title: actorTitle(name),
    note: uses > 0 ? `${name}, ${uses}x` : name,
    icon: "actor",
    color: COLORS.actor,
    command: {type: "add", name},
  }));
}

export default function AssetBrowser({tab, stage, places, actors, width, height, send}: Props) {
  const [search, setSearch] = useState("");
  const [top, setTop] = useState(0);
  const {tip, tipProps, hide} = useTip();
  useEffect(() => setTop(0), [tab]);
  const all = useMemo<Tile[]>(() => {
    switch (tab) {
      case "stages": return stageTiles(places);
      case "basics": return basicTiles(actors);
      case "actors": return actorTiles(actors);
    }
  }, [tab, places, actors]);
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
          {shown.map(({name, title, note, icon, color, command}, index) => {
            const at = firstRow * across + index;
            return (
              <div
                key={name}
                {...tipProps(withCode(title, name))}
                className={tab === "stages" && name === stage ? "tile current" : "tile"}
                style={{left: 8 + (at % across) * TILE_WIDTH, top: Math.floor(at / across) * TILE_HEIGHT}}
                onClick={() => send(command)}
              >
                <Icon name={icon} size={24} color={color} />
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
