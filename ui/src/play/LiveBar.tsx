import Segments from "../controls/Segments";
import {HERO, stageTitle} from "../courage";
import type {CameraMode, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {usePlaceWord} from "../stage/placeWord";

const CAMERAS: {key: CameraMode; title: string}[] = [
  {key: "free", title: "Free"},
  {key: "follow", title: `Follow ${HERO}`},
  {key: "game", title: "Game's view"},
  {key: "steer", title: "Steer the game"},
];

export default function LiveBar({send}: {send: Send}) {
  const live = useLatest("live");
  const {one} = usePlaceWord();
  const {changed} = useLatest("otherMods");
  if (!live.connected) return null;
  const {here, stage, camera, frozen, reason, canKeep} = live;
  return (
    <div className="live-place">
      {reason !== "" && <div className="view-group pause-reason">{`Paused by ${reason}`}</div>}
      <div className="view-group live">
        <div className="dot live-dot" />
        <span className="strong">{here ? "Live" : `The game is in ${stage === "" ? `no ${one}` : stageTitle(stage)}`}</span>
        <div className="divider" />
        <span className="quiet">Camera</span>
        <Segments options={CAMERAS} value={camera} onPick={(choice) => send({type: "liveCamera", camera: choice})} />
        <div className="divider" />
        <button className={frozen ? "view-word active" : "view-word"} onClick={() => send({type: "freeze", on: !frozen})}>
          {frozen ? "Resume" : "Pause"}
        </button>
        {frozen && (
          <button className="view-word" onClick={() => send({type: "advance"})}>
            Step
          </button>
        )}
        {here && (
          <button className="view-word" onClick={() => send({type: "placePlayer"})}>
            {`Put ${HERO} here`}
          </button>
        )}
        <button className={changed ? "view-word active" : "view-word"} onClick={() => send({type: "restartHere"})}>
          {changed ? "Restart with your changes" : "Restart here"}
        </button>
        {canKeep && (
          <button className="view-word" onClick={() => send({type: "keepPlace"})}>
            Keep this position
          </button>
        )}
      </div>
    </div>
  );
}
