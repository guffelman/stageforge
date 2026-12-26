import {useEffect, useMemo} from "react";

import Connection, {type ConnectionState} from "./Connection";
import Icon, {COLORS} from "./Icon";
import {isModProblem, problemCount} from "./log";
import {roomTitle} from "./names";
import {PROBLEMS} from "./ProblemsPanel";
import type {Play} from "./protocol";
import {inVersion} from "./sceneItems";
import {clearMessage, useGoTo, useLatest} from "./store";
import {useProblems} from "./useProblems";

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

export default function StatusBar() {
  const message = useLatest("message");
  const {state} = useLatest("play");
  const {stage, objects} = useLatest("scene");
  const {layer, room, selectedIds} = useLatest("state");
  const log = useLatest("log");
  const goTo = useGoTo();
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
          {`${count.toLocaleString()} objects, ${room === null ? "all rooms" : roomTitle(stage, room)}`}
        </span>
      )}
      {found > 0 && (
        <span className="status-part status-link" onClick={() => goTo(PROBLEMS)}>{`${problemCount(found)} in the project`}</span>
      )}
      {problems > 0 && (
        <span className="status-part status-link" onClick={() => goTo("console")}>{`${problemCount(problems)} in the console`}</span>
      )}
      <Connection {...GAME[state]} />
    </div>
  );
}
