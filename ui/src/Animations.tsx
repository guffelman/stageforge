import Icon, {COLORS} from "./Icon";
import List from "./List";
import {fileStem} from "./names";
import type {Clip, Send} from "./protocol";
import Section from "./Section";
import {useLatest} from "./store";
import {Tip, useTip} from "./Tip";

const FRAMES_PER_SECOND = 30;

const pathOf = ({archive, file}: Clip) => `${archive}/${file}`;

function titleOf(clip: Clip): string {
  const words = fileStem(clip.file).split("_").filter((word) => word !== "");
  const title = (words.length > 1 ? words.slice(1) : words).join(" ");
  return title.charAt(0).toUpperCase() + title.slice(1);
}

function sourceLabel(source: string): string {
  return source.startsWith("game:") ? `plays ${fileStem(source)}` : (source.split("/").pop() ?? source);
}

export default function Animations({send}: {send: Send}) {
  const clips = useLatest("clips");
  const {tip, tipProps, hide} = useTip();
  const playing = clips.clips.find((clip) => pathOf(clip) === clips.playing);
  const motion = clips.motion === "" ? clips.motions[0] : clips.motion;
  const canSwap = clips.default !== null && clips.default !== "" && clips.playing !== clips.default;

  if (clips.clips.length === 0) return null;

  return (
    <Section title="Animation" count={clips.clips.length}>
      <div className="well" onMouseLeave={hide}>
        <List items={clips.clips} keyOf={pathOf}>
          {(clip) => (
            <div
              {...tipProps(`${fileStem(clip.file)}, ${clip.loops ? "loops" : "plays once"}`)}
              className={clip === playing ? "line clip chosen" : "line clip"}
              onClick={() => send({type: "play", archive: clip.archive, file: clip.file})}
            >
              <span className="line-name">{titleOf(clip)}</span>
              {pathOf(clip) === clips.default && <span className="quiet">usual</span>}
              <div className="grow" />
              {clip.source !== null && <span className="edited">edited</span>}
              <span className="quiet">{`${(clip.frames / FRAMES_PER_SECOND).toFixed(1)} s`}</span>
            </div>
          )}
        </List>
      </div>
      {playing !== undefined && playing.source !== null && <span className="quiet">{sourceLabel(playing.source)}</span>}
      {clips.motions.length > 1 && (
        <div className="well">
          <List items={clips.motions} keyOf={(name) => name}>
            {(name) => (
              <div
                className={name === motion ? "line clip chosen" : "line clip"}
                onClick={() => send({type: "chooseMotion", name})}
              >
                <span className="line-name">{name}</span>
              </div>
            )}
          </List>
        </div>
      )}
      {playing !== undefined && (
        <div className="actions">
          <button className="action primary" onClick={() => send({type: "animate"})}>
            <Icon name="edit" color={COLORS.white} />
            <span>Edit in Blender</span>
          </button>
          <button className="action" onClick={() => send({type: "replaceClip"})}>
            Load file
          </button>
          {canSwap && (
            <button className="action" onClick={() => send({type: "makeDefault"})}>
              Set as default
            </button>
          )}
          {playing.source !== null && clips.playing !== clips.default && (
            <button className="action" onClick={() => send({type: "restoreClip"})}>
              Use original
            </button>
          )}
        </div>
      )}
      {clips.changed && (
        <div className="actions">
          <button className="action" onClick={() => send({type: "restoreDefault"})}>
            Reset default animation
          </button>
        </div>
      )}
      <Tip tip={tip} />
    </Section>
  );
}
