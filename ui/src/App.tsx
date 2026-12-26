import {useEffect, useState} from "react";

import {ASSETS, BOTTOM_TABS, tabOf} from "./bottomTabs";
import Confirm from "./Confirm";
import CutscenePreview from "./CutscenePreview";
import Dock, {TAB_HEIGHT} from "./Dock";
import {PLAYER} from "./groups";
import {useLayout} from "./layout";
import {useLinkPicking} from "./linking";
import LinkPanel from "./LinkPanel";
import LiveBar from "./LiveBar";
import MenuBar from "./MenuBar";
import ModelPanel from "./ModelPanel";
import type {Send} from "./protocol";
import RecentProjects from "./RecentProjects";
import SceneTree from "./SceneTree";
import SelectBox from "./SelectBox";
import SidePanel from "./SidePanel";
import Splitter from "./Splitter";
import StatusBar from "./StatusBar";
import {keepFolder, useEditorMessages, useGoTo, useLatest, useSend} from "./store";
import Toolbar from "./Toolbar";
import ViewTools from "./ViewTools";

const SCENE_TABS = [{key: "scene", title: "Scene", icon: "scene" as const}];
type SideTab = "inspector" | "link";
const INSPECTOR_TAB = {key: "inspector" as const, title: "Inspector", icon: "inspector" as const};
const LINK_TAB = {key: "link" as const, title: "Link", icon: "person" as const};
const MODEL_TABS = [{key: "inspector" as const, title: "Model", icon: "actor" as const}];

function SideDock({width, send}: {width: number; send: Send}) {
  const {model} = useLatest("model");
  const {selected} = useLatest("state");
  const {status} = useLatest("player");
  const {connected} = useLatest("live");
  const [side, setSide] = useState<SideTab>("inspector");
  const selectedId = selected?.id;
  const selectedPlayer = selected?.name === PLAYER;
  useEffect(() => {
    if (selectedId !== undefined) setSide(selectedPlayer ? "link" : "inspector");
  }, [selectedId, selectedPlayer]);

  if (model !== null) {
    return (
      <Dock tabs={MODEL_TABS} style={{width}}>
        <ModelPanel key={`${model.archive}/${model.file}`} model={model} send={send} />
      </Dock>
    );
  }
  const player = connected ? status : null;
  return (
    <Dock
      tabs={player === null ? [INSPECTOR_TAB] : [INSPECTOR_TAB, LINK_TAB]}
      active={player === null ? "inspector" : side}
      onPick={setSide}
      style={{width}}
    >
      {player !== null && side === "link" ? <LinkPanel status={player} send={send} /> : <SidePanel send={send} />}
    </Dock>
  );
}

function BottomDock({width, height, send}: {width: number; height: number; send: Send}) {
  const place = useLatest("place");
  const goTo = useGoTo();
  const {key: tab, Panel} = tabOf(place);
  const folder = useLatest("folder");
  const {scriptUnsaved} = useLatest("state");
  useEffect(() => {
    if (tab === ASSETS.key && place !== ASSETS.key) keepFolder(place);
  }, [tab, place]);
  return (
    <Dock
      tabs={BOTTOM_TABS}
      active={tab}
      marked={scriptUnsaved ? "script" : undefined}
      onPick={(next) => goTo(next === ASSETS.key ? folder : next)}
      style={{height}}
    >
      <Panel width={width} height={height - TAB_HEIGHT} send={send} />
    </Dock>
  );
}

export default function App() {
  useEditorMessages();
  const send = useSend();
  useLinkPicking(send);
  const {menus} = useLatest("menus");
  const {model} = useLatest("model");
  const {active: loading} = useLatest("loading");
  const {width, left, right, bottom, view, ...layout} = useLayout(send, menus.length > 0);
  return (
    <div className="app">
      {menus.length > 0 && <MenuBar send={send} />}
      <Toolbar send={send} />
      <div className="middle">
        <Dock tabs={SCENE_TABS} style={{width: left}}>
          <SceneTree width={left} height={view.height - TAB_HEIGHT} send={send} />
        </Dock>
        <Splitter axis="x" size={left} direction={1} onResize={layout.setLeft} />
        <div className="view">
          {model === null && <ViewTools send={send} />}
          <LiveBar send={send} />
          <CutscenePreview send={send} />
          <SelectBox width={view.width} height={view.height} />
          {loading && <span className="view-note">Loading rooms...</span>}
        </div>
        <Splitter axis="x" size={right} direction={-1} onResize={layout.setRight} />
        <SideDock width={right} send={send} />
      </div>
      <Splitter axis="y" size={bottom} direction={-1} onResize={layout.setBottom} />
      <BottomDock width={width} height={bottom} send={send} />
      <StatusBar />
      <RecentProjects send={send} />
      <Confirm send={send} />
    </div>
  );
}
