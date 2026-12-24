import {stageTitle} from "./names";
import type {CameraMode, Send} from "./protocol";
import Segments from "./Segments";
import {useLatest} from "./store";

const CAMERAS: {key: CameraMode; title: string}[] = [
  {key: "free", title: "Free"},
  {key: "follow", title: "Follow Link"},
  {key: "game", title: "Game's view"},
  {key: "steer", title: "Steer the game"},
];

export default function LiveBar({send}: {send: Send}) {
  const live = useLatest("live");
  if (!live.connected) return null;
  const {here, stage, camera, frozen, canKeep} = live;
  return (
    <div className="view-group live">
      <div className="dot live-dot" />
      <span className="strong">{here ? "Live" : `The game is in ${stage === "" ? "no stage" : stageTitle(stage)}`}</span>
      <div className="divider" />
      <span className="quiet">Camera</span>
      <Segments options={CAMERAS} value={camera} onPick={(choice) => send({type: "liveCamera", camera: choice})} />
      <div className="divider" />
      <button className={frozen ? "view-word active" : "view-word"} onClick={() => send({type: "freeze", on: !frozen})}>
        {frozen ? "Resume" : "Freeze"}
      </button>
      {here && (
        <button className="view-word" onClick={() => send({type: "placePlayer"})}>
          Put Link here
        </button>
      )}
      {canKeep && (
        <button className="view-word" onClick={() => send({type: "keepPlace"})}>
          Keep this position
        </button>
      )}
    </div>
  );
}
