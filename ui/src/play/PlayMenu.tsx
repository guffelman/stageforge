import {useEffect} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import Segments from "../controls/Segments";
import {saveName} from "../courage";
import type {Play, Send} from "../state/protocol";
import {showSaves, useLatest} from "../state/store";
import SaveList from "./SaveList";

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
  useEffect(() => send({type: "findSaves"}), [send]);
  return (
    <Popover className="play-menu" onClose={() => showSaves(false)}>
      <div className="play-head">
        <span className="strong">Start from a save</span>
        <span className="quiet">Played as a copy, so your save is never changed</span>
      </div>
      <SaveList send={send} />
      <Program play={play} send={send} />
    </Popover>
  );
}

export default function PlayMenu({disabled, send}: {disabled: boolean; send: Send}) {
  const play = useLatest("play");
  const {chosen} = useLatest("saves");
  const open = useLatest("savesShown");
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
        <button className={open ? "play-from open" : "play-from"} onClick={() => showSaves(!open)}>
          <span className="line-name">{chosen === null ? "New game" : saveName(chosen.name)}</span>
          <Icon name="closed" size={9} color={COLORS.quiet} />
        </button>
      </div>
      {open && <PlayOptions play={play} send={send} />}
    </div>
  );
}
