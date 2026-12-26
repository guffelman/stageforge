import {useMemo, useState} from "react";

import {matcher, toggled} from "../controls/filter";
import {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import Search from "../controls/Search";
import {isProblem, problemCount} from "../state/log";
import type {LogSource} from "../state/protocol";
import {clearLog, useLatest} from "../state/store";
import CommandLine from "./CommandLine";

const SOURCES: {key: LogSource; title: string; color: string}[] = [
  {key: "game", title: "Game", color: "var(--game)"},
  {key: "engine", title: "Engine", color: "var(--engine)"},
  {key: "mods", title: "Mods", color: "var(--mods)"},
];
const BARS_HEIGHT = 66;
const ROW = 18;

export default function Console({height, send}: PanelProps) {
  const lines = useLatest("log");
  const {connected} = useLatest("live");
  const [hidden, setHidden] = useState<ReadonlySet<LogSource>>(new Set());
  const [mod, setMod] = useState<string | null>(null);
  const [problems, setProblems] = useState(false);
  const [search, setSearch] = useState("");

  const mods = useMemo(() => [...new Set(lines.map((line) => line.mod))].filter((name) => name !== "").sort(), [lines]);
  const shown = useMemo(() => {
    const matches = matcher(search);
    return lines.filter(
      (line) =>
        !hidden.has(line.source) &&
        (mod === null || line.source !== "mods" || line.mod === mod) &&
        (!problems || isProblem(line)) &&
        matches(`${line.mod} ${line.text}`),
    );
  }, [lines, hidden, mod, problems, search]);

  const count = useMemo(() => lines.filter(isProblem).length, [lines]);

  const filterChip = (key: string, title: string, color: string, on: boolean, onClick: () => void) => (
    <button key={key} className={on ? "chip on" : "chip"} onClick={onClick}>
      <div className="dot" style={{background: color}} />
      <span>{title}</span>
    </button>
  );

  return (
    <div className="console" style={{height}}>
      <div className="panel-bar">
        {SOURCES.map(({key, title, color}) =>
          filterChip(key, title, color, !hidden.has(key), () => setHidden(toggled(hidden, key))),
        )}
        {!hidden.has("mods") && mods.length > 0 && <div className="divider" />}
        {!hidden.has("mods") &&
          mods.map((name) => filterChip(name, name, COLORS.area, mod === name, () => setMod(mod === name ? null : name)))}
        <div className="grow" />
        {filterChip("problems", problemCount(count), COLORS.chest, problems, () => setProblems(!problems))}
        <Search hint="Search" value={search} onChange={setSearch} />
        <button className="tool-text" onClick={clearLog}>
          Clear
        </button>
      </div>
      <List items={shown} height={height - BARS_HEIGHT} row={ROW} follow keyOf={({id}) => id}>
        {({source, level, time, mod: name, text}) => (
          <div className={`console-line ${level} ${source}`}>
            {source !== "command" && <span className="console-time">{time}</span>}
            {source !== "command" && <span className="console-tag">{(name === "" ? source : name).toLowerCase()}</span>}
            <span className="console-text">{text}</span>
          </div>
        )}
      </List>
      <CommandLine connected={connected} send={send} />
    </div>
  );
}
