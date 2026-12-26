import Icon, {COLORS} from "../controls/Icon";
import OnOff from "../controls/OnOff";
import type {OtherMod, Send} from "../state/protocol";

export default function ModHeader({mod, send}: {mod: OtherMod; send: Send}) {
  const {folder, name, version, author, on, groups} = mod;
  const about = [version, author && `by ${author}`].filter(Boolean).join(" ");
  return (
    <div className="mod-header">
      <Icon name="script" size={18} color={COLORS.actor} />
      <div className="mod-about">
        <span className="strong line-name">{name}</span>
        <span className="quiet line-name">{about}</span>
      </div>
      <div className="grow" />
      {groups.length > 0 && (
        <button className="link" onClick={() => send({type: "resetModOptions", folder})}>
          Reset to the mod's defaults
        </button>
      )}
      <span className="quiet">Use this mod</span>
      <OnOff on={on} onChange={(next) => send({type: "setModOn", folder, on: next})} />
    </div>
  );
}
