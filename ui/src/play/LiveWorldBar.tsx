import Segments from "../controls/Segments";
import {usePlaceWord} from "../stage/placeWord";
import type {CameraMode, Send} from "../state/protocol";
import {useLatest} from "../state/store";

const CAMERAS: {key: CameraMode; title: string}[] = [
  {key: "free", title: "Free"},
  {key: "follow", title: "Follow the player"},
  {key: "game", title: "Game's view"},
  {key: "steer", title: "Steer the game"},
];

const titleOf = (state: string, here: boolean, place: string) =>
  state === "connecting" ? "Connecting to the game" : here ? "Live" : `Open ${place} of this game to see it live`;

const waitText = (waits: number, refusal: string) =>
  `${waits === 1 ? "1 change waits" : `${waits} changes wait`} for the next Play${refusal === "" ? "" : `: ${refusal}`}`;

export default function LiveWorldBar({send}: {send: Send}) {
  const {state, here, camera, steers, places, frozen, pace, strangeWeather, freezes, advances, leftOut, waits, refusal} = useLatest("liveWorld");
  const {a} = usePlaceWord();
  if (state === "off") return null;
  const cameras = CAMERAS.filter(({key}) => steers || key !== "steer");
  return (
    <div className="live-place">
      <div className="view-group live">
        <div className="dot live-dot" />
        <span className="strong">{titleOf(state, here, a)}</span>
        <div className="divider" />
        {here && (
          <>
            <span className="quiet">Camera</span>
            <Segments options={cameras} value={camera} onPick={(choice) => send({type: "worldCamera", camera: choice})} />
            <div className="divider" />
            {waits > 0 && <span className="quiet">{waitText(waits, refusal)}</span>}
            {strangeWeather !== "" && <span className="quiet">{`The game's weather ${strangeWeather} is not known here`}</span>}
            {leftOut > 0 && <span className="quiet">{`${leftOut} too many to show`}</span>}
            {places && (
              <button className="view-word" onClick={() => send({type: "placeInWorld"})}>
                Put the player here
              </button>
            )}
          </>
        )}
        {frozen && pace > 0 && pace < 1 && <span className="quiet">{`Slowed to ${Math.round(pace * 100)} %`}</span>}
        {freezes && (
          <button className={frozen ? "view-word active" : "view-word"} onClick={() => send({type: "freezeWorld", on: !frozen})}>
            {frozen ? "Resume" : "Pause"}
          </button>
        )}
        {advances && frozen && (
          <button className="view-word" onClick={() => send({type: "advanceWorld"})}>
            Step
          </button>
        )}
        <button className="view-word" onClick={() => send({type: "leaveGame"})}>
          Disconnect
        </button>
      </div>
    </div>
  );
}
