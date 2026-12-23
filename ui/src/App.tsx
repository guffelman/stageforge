import {useBridge, useBridgeEvent} from "@getcreact/creact";
import {useCallback, useEffect, useMemo, useState} from "react";

import AssetBrowser, {type Tab} from "./AssetBrowser";
import Icon, {COLORS} from "./Icon";
import Inspector from "./Inspector";
import {layerOf} from "./kinds";
import {useLayout} from "./layout";
import {stageTitle} from "./names";
import type {
  Actor,
  Clips,
  Command,
  EditorState,
  Event,
  ListedObject,
  Message,
  Play,
  Send,
  Tool,
} from "./protocol";
import PlayButton from "./PlayButton";
import Rooms from "./Rooms";
import SceneTree from "./SceneTree";
import StagePanel from "./StagePanel";
import Splitter from "./Splitter";
import TimeSlider from "./TimeSlider";
import Versions from "./Versions";

const MESSAGE_TIME = 5000;
const TAB_HEIGHT = 26;
const INITIAL_STATE: EditorState = {
  selected: null,
  tool: "move",
  snapping: false,
  speed: 0,
  hour: 12,
  layer: 0,
  room: null,
  canUndo: false,
  canRedo: false,
  unsaved: false,
};
const NO_CLIPS: Clips = {clips: [], playing: null, default: null, motions: [], motion: ""};
const NO_PLAY: Play = {state: "stopped", framework: "", frameworks: [], program: "", problems: []};
const TOOLS: Tool[] = ["move", "turn", "scale"];
const HINTS = [
  ["WASD", "Fly"],
  ["Q E", "Down, up"],
  ["Right mouse", "Look"],
  ["Shift", "Faster"],
  ["1 2 3", "Move, turn, scale"],
  ["F", "Go to selected"],
  ["G", "Drop to ground"],
  ["F5", "Play"],
] as const;

const sortedUnique = (values: (number | null)[]) =>
  [...new Set(values)].filter((value) => value !== null).sort((a, b) => a - b);

export default function App() {
  const bridge = useBridge<Command, Event>();
  const send: Send = useCallback((command) => bridge.dispatch(command), [bridge]);
  const [stages, setStages] = useState<string[]>([]);
  const [own, setOwn] = useState<string[]>([]);
  const [actors, setActors] = useState<Actor[]>([]);
  const [stage, setStage] = useState("");
  const [objects, setObjects] = useState<ListedObject[]>([]);
  const [state, setState] = useState(INITIAL_STATE);
  const [clips, setClips] = useState(NO_CLIPS);
  const [scripts, setScripts] = useState<string[]>([]);
  const [play, setPlay] = useState(NO_PLAY);
  const [loading, setLoading] = useState(false);
  const [tab, setTab] = useState<Tab>("stages");
  const [message, setMessage] = useState<Message | null>(null);
  const layout = useLayout(send);

  useBridgeEvent<Event>((event) => {
    switch (event.type) {
      case "stages":
        setStages(event.names);
        return setOwn(event.own);
      case "scene":
        setStage(event.stage);
        setObjects(event.objects);
        if (event.stage !== stage && event.stage !== "") setTab("actors");
        return;
      case "actors": return setActors(event.actors);
      case "state": return setState(event);
      case "clips": return setClips(event);
      case "scripts": return setScripts(event.names);
      case "play": return setPlay(event);
      case "loading": return setLoading(event.active);
      case "message": return setMessage(event);
    }
  });
  useEffect(() => send({type: "ready"}), [send]);
  useEffect(() => {
    if (message === null) return;
    const timer = setTimeout(() => setMessage(null), MESSAGE_TIME);
    return () => clearTimeout(timer);
  }, [message]);

  const {selected, tool, layer} = state;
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
      <div className="toolbar">
        <Icon name="stage" size={16} color={COLORS.stage} />
        <span className="stage-name">{stage === "" ? "No stage open" : stageTitle(stage)}</span>
        {stageTitle(stage) !== stage && <span className="code">{`(${stage})`}</span>}
        <div className="divider" />
        <button className="tool-text" onClick={() => send({type: "create"})}>
          <Icon name="stage" />
          <span>New stage</span>
        </button>
        <button className="tool-text" disabled={!own.includes(stage)} onClick={() => send({type: "import"})}>
          <Icon name="actor" />
          <span>Add model</span>
        </button>
        <div className="divider" />
        <button className={state.unsaved ? "tool-text primary" : "tool-text"} onClick={() => send({type: "save"})}>
          <Icon name="save" color={state.unsaved ? COLORS.white : COLORS.text} />
          <span>{state.unsaved ? "Save changes" : "Saved"}</span>
        </button>
        <PlayButton play={play} disabled={stage === ""} send={send} />
        <div className="divider" />
        <button className="tool-button" disabled={!state.canUndo} onClick={() => send({type: "undo"})}>
          <Icon name="undo" />
        </button>
        <button className="tool-button" disabled={!state.canRedo} onClick={() => send({type: "redo"})}>
          <Icon name="redo" />
        </button>
        <Versions layers={layers} shown={layer} send={send} />
        <TimeSlider hour={state.hour} right={layout.width - 10} onChange={(hour) => send({type: "hour", hour})} />
      </div>
      <div className="middle">
        <div className="dock" style={{width: left}}>
          <div className="tabs">
            <div className="tab active">Scene</div>
          </div>
          <SceneTree stage={stage} objects={shown} selected={selected} height={view.height - TAB_HEIGHT} send={send} />
        </div>
        <Splitter axis="x" size={left} direction={1} onResize={layout.setLeft} />
        <div className="view">
          <div className="strip">
            {TOOLS.map((name) => (
              <button
                key={name}
                className={name === tool ? "strip-button active" : "strip-button"}
                onClick={() => send({type: "tool", tool: name})}
              >
                <Icon name={name} size={18} color={COLORS.white} />
              </button>
            ))}
            <div className="gap" />
            <button
              className={state.snapping ? "strip-button active" : "strip-button"}
              onClick={() => send({type: "snap", on: !state.snapping})}
            >
              <Icon name="magnet" size={18} color={COLORS.white} />
            </button>
            <button className="strip-button" onClick={() => send({type: "ground"})}>
              <Icon name="drop" size={18} color={COLORS.white} />
            </button>
          </div>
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
            <Inspector key={selected.id} stage={stage} object={selected} clips={clips} scripts={scripts} send={send} />
          )}
        </div>
      </div>
      <Splitter axis="y" size={bottom} direction={-1} onResize={layout.setBottom} />
      <div className="dock" style={{height: bottom}}>
        <div className="tabs">
          <div className={tab === "stages" ? "tab active" : "tab"} onClick={() => setTab("stages")}>
            Stages
          </div>
          <div className={tab === "actors" ? "tab active" : "tab"} onClick={() => setTab("actors")}>
            Actors
          </div>
        </div>
        <AssetBrowser
          tab={tab}
          stage={stage}
          stages={stages}
          own={own}
          actors={actors}
          width={layout.width}
          height={bottom - TAB_HEIGHT}
          send={send}
          onOpen={(name) => send({type: "open", stage: name})}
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
    </div>
  );
}
