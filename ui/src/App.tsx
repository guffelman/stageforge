import {useEffect, useMemo, useState} from "react";

import AssetBrowser, {TABS, type Tab} from "./AssetBrowser";
import Inspector from "./Inspector";
import {layerOf} from "./kinds";
import {useLayout} from "./layout";
import LeaveDialog from "./LeaveDialog";
import Rooms from "./Rooms";
import SceneTree from "./SceneTree";
import StagePanel from "./StagePanel";
import Splitter from "./Splitter";
import Toolbar from "./Toolbar";
import {useEditor} from "./useEditor";
import ViewTools from "./ViewTools";

const TAB_HEIGHT = 26;
const HINTS = [
  ["WASD", "Fly"],
  ["Q E", "Down, up"],
  ["Right mouse", "Look"],
  ["Shift", "Faster"],
  ["1 2 3", "Move, turn, scale"],
  ["F", "Go to selected"],
  ["G", "Drop to ground"],
  ["B", "Show what is solid"],
  ["F5", "Play"],
] as const;

const sortedUnique = (values: (number | null)[]) =>
  [...new Set(values)].filter((value) => value !== null).sort((a, b) => a - b);

export default function App() {
  const {stage, objects, places, actors, state, clips, scripts, play, loading, message, leaving, setLeaving, send} =
    useEditor();
  const [tab, setTab] = useState<Tab>("stages");
  const layout = useLayout(send);
  useEffect(() => {
    if (stage !== "") setTab("basics");
  }, [stage]);

  const {selected, layer} = state;
  const layers = useMemo(() => sortedUnique(objects.map(({tag}) => layerOf(tag))), [objects]);
  const rooms = useMemo(() => sortedUnique(objects.map(({room}) => room)), [objects]);
  const scripted = useMemo(() => objects.filter(({script}) => script !== "").length, [objects]);
  const shown = useMemo(
    () => objects.filter(({tag}) => layer === null || (layerOf(tag) ?? layer) === layer),
    [objects, layer],
  );
  const {left, right, bottom, view} = layout;

  return (
    <div className="app">
      <Toolbar
        stage={stage}
        isOwn={places.own.includes(stage)}
        state={state}
        layers={layers}
        play={play}
        width={layout.width}
        send={send}
      />
      <div className="middle">
        <div className="dock" style={{width: left}}>
          <div className="tabs">
            <div className="tab active">Scene</div>
          </div>
          <SceneTree stage={stage} objects={shown} selected={selected} height={view.height - TAB_HEIGHT} send={send} />
        </div>
        <Splitter axis="x" size={left} direction={1} onResize={layout.setLeft} />
        <div className="view">
          <ViewTools state={state} send={send} />
          <Rooms stage={stage} rooms={rooms} shown={state.room} send={send} />
          <div className="view-note">
            <span>{loading ? "Loading rooms..." : `Speed ${Math.round(state.speed / 100)} m/s`}</span>
          </div>
        </div>
        <Splitter axis="x" size={right} direction={-1} onResize={layout.setRight} />
        <div className="dock" style={{width: right}}>
          <div className="tabs">
            <div className="tab active">Inspector</div>
          </div>
          {selected === null ? (
            <StagePanel play={play} stage={stage} scripts={scripts} scripted={scripted} send={send} />
          ) : (
            <Inspector
              key={selected.id}
              stage={stage}
              object={selected}
              objects={objects}
              places={places}
              clips={clips}
              scripts={scripts}
              send={send}
            />
          )}
        </div>
      </div>
      <Splitter axis="y" size={bottom} direction={-1} onResize={layout.setBottom} />
      <div className="dock" style={{height: bottom}}>
        <div className="tabs">
          {TABS.map(({key, title}) => (
            <div key={key} className={key === tab ? "tab active" : "tab"} onClick={() => setTab(key)}>
              {title}
            </div>
          ))}
        </div>
        <AssetBrowser
          tab={tab}
          stage={stage}
          places={places}
          actors={actors}
          width={layout.width}
          height={bottom - TAB_HEIGHT}
          send={send}
        />
      </div>
      <div className="status">
        {message !== null ? (
          <span className={message.failed ? "error" : ""}>{message.text}</span>
        ) : (
          HINTS.map(([key, meaning]) => (
            <div key={key} className="hint">
              <span className="key">{key}</span>
              <span>{meaning}</span>
            </div>
          ))
        )}
      </div>
      {leaving !== null && (
        <LeaveDialog stage={stage} command={leaving} send={send} onClose={() => setLeaving(null)} />
      )}
    </div>
  );
}
