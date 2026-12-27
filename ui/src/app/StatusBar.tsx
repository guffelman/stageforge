import {useEffect, useMemo} from "react";

import Icon, {COLORS} from "../controls/Icon";
import {roomTitle} from "../courage";
import {PROBLEMS} from "../project/ProblemsPanel";
import {useProblems} from "../project/useProblems";
import {inVersion} from "../stage/sceneItems";
import {turnDrawer} from "../state/layouts";
import {isModProblem, problemCount} from "../state/log";
import {useOpenPlace} from "../stage/PlacePanel";
import type {Play} from "../state/protocol";
import {clearMessage, useLatest} from "../state/store";
import Connection, {type ConnectionState} from "./Connection";

const MESSAGE_TIME = 5000;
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
  const {state} = useLatest("play");
  const {stage, objects} = useLatest("scene");
  const {layer, room, selectedIds} = useLatest("state");
  const place = useOpenPlace();
  const log = useLatest("log");
  const found = useProblems().length;
  const count = useMemo(() => inVersion(objects, layer).length, [objects, layer]);
  const problems = useMemo(() => log.filter(isModProblem).length, [log]);
  useEffect(() => {
    if (message === null || message.failed) return;
    const timer = setTimeout(clearMessage, MESSAGE_TIME);
    return () => clearTimeout(timer);
  }, [message]);

  return (
    <div className="status">
      {message === null ? (
        <Hints />
      ) : (
        <span className={message.failed ? "status-message failed" : "status-message"}>{message.text}</span>
      )}
      {message?.failed && (
        <button className="tool-button" onClick={clearMessage}>
          <Icon name="close" size={11} color={COLORS.quiet} />
        </button>
      )}
      <div className="grow" />
      {selectedIds.length > 0 && <span className="status-part">{`${selectedIds.length} selected`}</span>}
      {stage !== "" && (
        <span className="status-part">
          {place === undefined ? `${count.toLocaleString()} objects, ${room === null ? "all rooms" : roomTitle(stage, room)}` : `${count.toLocaleString()} changed`}
        </span>
      )}
      <DrawerLink panel={PROBLEMS} count={found} place="project" quiet="No problems" />
      <DrawerLink panel="console" count={problems} place="console" quiet="Console" />
      <Connection {...GAME[state]} />
    </div>
  );
}
