import Icon, {COLORS} from "../controls/Icon";
import OnOff from "../controls/OnOff";
import Row from "../controls/Row";
import type {OtherMod, Send} from "../state/protocol";
import {useLatest} from "../state/store";

function ModRow({mod, send}: {mod: OtherMod; send: Send}) {
  const {folder, name, version, problem} = mod;
  return (
    <div className="project-stage">
      <Icon name="script" size={13} color={COLORS.quiet} />
      <span className="line-name">{name}</span>
      <span className={problem === null ? "quiet" : "problem line-name"}>{problem ?? version}</span>
      <div className="grow" />
      <button className="tool-button" onClick={() => send({type: "removeMod", folder})}>
        <Icon name="remove" size={12} />
      </button>
    </div>
  );
}

export default function OtherMods({send}: {send: Send}) {
  const {mods, restartsGame} = useLatest("otherMods");
  return (
    <div className="project-form">
      <span className="form-title">Other mods in the game</span>
      <span className="quiet">Play copies these in too, from the folders you work in</span>
      {mods.length > 0 && (
        <div className="well">
          {mods.map((mod) => (
            <ModRow key={mod.folder} mod={mod} send={send} />
          ))}
        </div>
      )}
      <button className="action" onClick={() => send({type: "addMod"})}>Add a mod folder</button>
      {mods.length > 0 && (
        <Row label="Restart on a change">
          <OnOff on={restartsGame} onChange={(on) => send({type: "restartOnChange", on})} />
          <span className="quiet">Same place, same progress</span>
        </Row>
      )}
    </div>
  );
}
