import {useMemo} from "react";

import {roomTitle} from "../courage";
import {useHasRooms} from "../stage/Rooms";
import {PROBLEMS} from "../project/ProblemsPanel";
import {useProblems} from "../project/useProblems";
import {inVersion} from "../stage/sceneItems";
import {turnDrawer} from "../state/layouts";
import {isModProblem, problemCount} from "../state/log";
import {useOpenPlace} from "../stage/PlacePanel";
import type {Play} from "../state/protocol";
import {useLatest} from "../state/store";
import Connection, {type ConnectionState} from "./Connection";
import Message from "./Message";
import {useShowsView} from "./Workspace";

const HINTS = [
  ["WASD", "Fly"],
  ["Q E", "Down, up"],
  ["Right mouse", "Look"],
  ["Shift", "Faster"],
] as const;
const GAME: Record<Play["state"], {state: ConnectionState; text: string}> = {
  stopped: {state: "off", text: "Game not running"},
  starting: {state: "waiting", text: "Starting the game"},
  playing: {state: "on", text: "Game running"},
  stopping: {state: "waiting", text: "Stopping the game"},
};

function Hints() {
  return HINTS.map(([key, meaning]) => (
    <div key={key} className="status-part">
      <span className="key">{key}</span>
      <span>{meaning}</span>
    </div>
  ));
}

function DrawerLink({panel, count, place, quiet}: {panel: string; count: number; place: string; quiet: string}) {
  return (
    <span className={count > 0 ? "status-part status-link" : "status-part status-open"} onClick={() => turnDrawer(panel)}>
      {count > 0 ? `${problemCount(count)} in the ${place}` : quiet}
    </span>
  );
}

export default function StatusBar() {
  const message = useLatest("message");
  const showsView = useShowsView();
  const {state} = useLatest("play");
  const {connected} = useLatest("live");
  const isLinked = useLatest("liveWorld").state === "connected" || connected;
  const {stage, objects} = useLatest("scene");
  const {layer, room, selectedIds} = useLatest("state");
  const place = useOpenPlace();
  const hasRooms = useHasRooms();
  const world = useLatest("world");
  const log = useLatest("log");
  const found = useProblems().length;
  const count = useMemo(() => inVersion(objects, layer).length, [objects, layer]);
  const changed = world.open ? world.added + world.changed + world.removed : count;
  const shownRoom = hasRooms ? (room === null ? "all rooms" : roomTitle(stage, room)) : "";
  const problems = useMemo(() => log.filter(isModProblem).length, [log]);

  return (
    <div className="status">
      {message !== null && <Message />}
      {message === null && showsView && <Hints />}
      <div className="grow" />
      {selectedIds.length > 0 && <span className="status-part">{`${selectedIds.length} selected`}</span>}
      {stage !== "" && (
        <span className="status-part">
          {place === undefined ? [`${count.toLocaleString()} objects`, shownRoom].filter(Boolean).join(", ") : `${changed.toLocaleString()} changed`}
        </span>
      )}
      {world.lost > 0 && <span className="status-part failed">{`${world.lost.toLocaleString()} no longer in the game`}</span>}
      <DrawerLink panel={PROBLEMS} count={found} place="project" quiet="No problems" />
      <DrawerLink panel="console" count={problems} place="console" quiet="Console" />
      <Connection {...GAME[state === "stopped" && isLinked ? "playing" : state]} />
    </div>
  );
}
