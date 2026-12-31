import {useEffect} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import Segments from "../controls/Segments";
import {saveName} from "../courage";
import type {Play, Send} from "../state/protocol";
import {useMissingDisc} from "../project/useMissingDisc";
import {showSaves, useLatest} from "../state/store";
import SaveList from "./SaveList";

const LABELS = {stopped: "Play", starting: "Starting", playing: "Stop", stopping: "Stopping"} as const;

const titleOf = ({framework, frameworks}: Play) => frameworks.find(({id}) => id === framework)?.title ?? "the game";

function Program({play, send}: {play: Play; send: Send}) {
  const {framework, frameworks, parts, program} = play;
  const title = titleOf(play);
  const usesDisc = useLatest("modules").some(({id, disc}) => id === framework && disc);
  return (
    <div className="play-foot">
      <div className="play-program">
        <span>{title}</span>
        {parts.includes("launcher") && <span className="quiet line-name">{program === "" ? "Not chosen yet" : program}</span>}
      </div>
      {frameworks.length > 1 && (
        <Segments
          options={frameworks.map((one) => ({key: one.id, title: one.title}))}
          value={framework}
          onPick={(id) => send({type: "framework", id})}
        />
      )}
      {parts.includes("launcher") ? (
        <>
          <button className="action" onClick={() => send({type: "chooseGame"})}>{`Choose ${title}`}</button>
          {usesDisc && <button className="action" onClick={() => send({type: "chooseDisc"})}>Choose game disc</button>}
          <button className="action" onClick={() => send({type: "connectGame"})}>Connect to an open game</button>
        </>
      ) : (
        <span className="quiet">{`Stageforge cannot start ${title} yet`}</span>
      )}
    </div>
  );
}

function PlayOptions({play, send}: {play: Play; send: Send}) {
  useEffect(() => send({type: "findSaves"}), [send]);
  return (
    <Popover className="play-menu" onClose={() => showSaves(false)}>
      {play.parts.includes("saves") && (
        <>
          <div className="play-head">
            <span className="strong">Start from a save</span>
            <span className="quiet">Played as a copy, so your save is never changed</span>
          </div>
          <SaveList send={send} />
        </>
      )}
      <Program play={play} send={send} />
    </Popover>
  );
}

export default function PlayMenu({disabled, send}: {disabled: boolean; send: Send}) {
  const play = useLatest("play");
  const {chosen} = useLatest("saves");
  const open = useLatest("savesShown");
  const stopped = play.state === "stopped";
  const hasLauncher = play.parts.includes("launcher");
  const start = chosen === null ? "New game" : saveName(chosen.name);
  const title = titleOf(play);
  const noDisc = useMissingDisc();
  return (
    <div className="play">
      <div className="play-buttons">
        {hasLauncher && (
          <button
            className={stopped ? "play-main" : "play-main running"}
            disabled={(disabled && noDisc === undefined) || play.state === "stopping"}
            onClick={() => send({type: stopped ? "playGame" : "stopGame"})}
          >
            <Icon name={stopped ? "play" : "stop"} size={13} color={COLORS.white} />
            <span>{LABELS[play.state]}</span>
          </button>
        )}
        <button className={open ? "play-from open" : "play-from"} onClick={() => showSaves(!open)}>
          <span className="line-name">{hasLauncher ? start : title}</span>
          <Icon name="closed" size={9} color={COLORS.quiet} />
        </button>
      </div>
      {open && <PlayOptions play={play} send={send} />}
    </div>
  );
}
