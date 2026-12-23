import Icon, {COLORS} from "./Icon";
import type {Play, Send} from "./protocol";

const LABELS = {stopped: "Play", starting: "Starting", playing: "Stop", stopping: "Stopping"} as const;

export default function PlayButton({play, disabled, send}: {play: Play; disabled: boolean; send: Send}) {
  const stopped = play.state === "stopped";
  return (
    <button
      className={stopped ? "tool-text play" : "tool-text playing"}
      disabled={disabled || play.state === "stopping"}
      onClick={() => send({type: stopped ? "playGame" : "stopGame"})}
    >
      <Icon name={stopped ? "play" : "stop"} color={COLORS.white} />
      <span>{LABELS[play.state]}</span>
    </button>
  );
}
