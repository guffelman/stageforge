import {useEffect, useState} from "react";

import Confirm from "./Confirm";
import Dock, {TAB_HEIGHT} from "./Dock";
import Finder from "./Finder";
import {PLAYER} from "./groups";
import {openPanel, revealPanel, turnDrawer, useLayouts} from "./layouts";
import {useLinkPicking} from "./linking";
import MenuBar from "./MenuBar";
import {PANELS} from "./panels";
import Rail from "./Rail";
import RecentProjects from "./RecentProjects";
import StatusBar from "./StatusBar";
import {useEditorMessages, useLatest, useSend} from "./store";
import Toolbar from "./Toolbar";
import Workspace from "./Workspace";
import {DRAWER} from "./workspaces";

const MENU_BAR = 26;
const TOOLBAR = 44;
const STATUS = 26;
const RAIL = 60;
const DRAWER_HEIGHT = 220;

function useWindowSize() {
  const [size, setSize] = useState({width: window.innerWidth, height: window.innerHeight});
  useEffect(() => {
    const resized = () => setSize({width: window.innerWidth, height: window.innerHeight});
    window.addEventListener("resize", resized);
    return () => window.removeEventListener("resize", resized);
  }, []);
  return size;
}

function useFollowSelection() {
  const {selected} = useLatest("state");
  const {connected} = useLatest("live");
  const id = selected?.id;
  const panel = selected?.name === PLAYER && connected ? "link" : "inspector";
  useEffect(() => {
    if (id !== undefined) revealPanel(panel);
  }, [id, panel]);
  const {model} = useLatest("model");
  const isModelOpen = model !== null;
  useEffect(() => {
    if (isModelOpen) openPanel("inspector");
  }, [isModelOpen]);
}

export default function App() {
  useEditorMessages();
  const send = useSend();
  useLinkPicking(send);
  useFollowSelection();
  const {menus} = useLatest("menus");
  const {drawer, finding} = useLayouts();
  const {width, height} = useWindowSize();
  const top = TOOLBAR + (menus.length > 0 ? MENU_BAR : 0);
  const low = drawer === null ? undefined : PANELS.get(drawer);
  const whole = {x: RAIL, y: top, width: width - RAIL, height: height - top - STATUS - (low === undefined ? 0 : DRAWER_HEIGHT)};
  return (
    <div className="app">
      {menus.length > 0 && <MenuBar send={send} />}
      <Toolbar send={send} />
      <Rail top={top} bottom={STATUS} />
      <div className="filler" />
      <Workspace whole={whole} send={send} />
      {low !== undefined && (
        <Dock tabs={DRAWER.flatMap((key) => PANELS.get(key) ?? [])} active={low.key} onPick={turnDrawer} style={{height: DRAWER_HEIGHT, marginLeft: RAIL}}>
          <low.Panel width={width - RAIL} height={DRAWER_HEIGHT - TAB_HEIGHT} send={send} />
        </Dock>
      )}
      <StatusBar />
      <RecentProjects send={send} />
      <Confirm send={send} />
      {finding && <Finder send={send} />}
    </div>
  );
}
