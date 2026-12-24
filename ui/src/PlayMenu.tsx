import Icon, {COLORS} from "./Icon";
import Popover from "./Popover";
import type {Play, Send} from "./protocol";
import Segments from "./Segments";
import {showPlay, useLatest} from "./store";

const LABELS = {stopped: "Play", starting: "Starting", playing: "Stop", stopping: "Stopping"} as const;

function Program({play, send}: {play: Play; send: Send}) {
  const {framework, frameworks, program} = play;
  const title = frameworks.find(({id}) => id === framework)?.title ?? "the game";
  return (
    <div className="play-foot">
      <div className="play-program">
        <span>{title}</span>
        <span className="quiet line-name">{program === "" ? "Not chosen yet" : program}</span>
      </div>
      {frameworks.length > 1 && (
        <Segments
          options={frameworks.map((one) => ({key: one.id, title: one.title}))}
          value={framework}
          onPick={(id) => send({type: "framework", id})}
        />
      )}
      <button className="action" onClick={() => send({type: "chooseGame"})}>{`Choose ${title}`}</button>
      <button className="action" onClick={() => send({type: "connectGame"})}>Connect to an open game</button>
    </div>
  );
}

function PlayOptions({play, send}: {play: Play; send: Send}) {
  return (
    <Popover className="play-menu" onClose={() => showPlay(false)}>
      <Program play={play} send={send} />
    </Popover>
  );
}

export default function PlayMenu({disabled, send}: {disabled: boolean; send: Send}) {
  const play = useLatest("play");
  const open = useLatest("playShown");
  const stopped = play.state === "stopped";
  return (
    <div className="play">
      <div className="play-buttons">
        <button
          className={stopped ? "play-main" : "play-main running"}
          disabled={disabled || play.state === "stopping"}
          onClick={() => send({type: stopped ? "playGame" : "stopGame"})}
        >
          <Icon name={stopped ? "play" : "stop"} size={13} color={COLORS.white} />
          <span>{LABELS[play.state]}</span>
        </button>
        <button className={open ? "play-from open" : "play-from"} onClick={() => showPlay(!open)}>
          <span className="line-name">Options</span>
          <Icon name="closed" size={9} color={COLORS.quiet} />
        </button>
      </div>
      {open && <PlayOptions play={play} send={send} />}
    </div>
  );
}
