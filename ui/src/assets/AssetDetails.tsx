import Icon, {COLORS} from "../controls/Icon";
import Subject from "../controls/Subject";
import SureButton from "../controls/SureButton";
import type {Send} from "../state/protocol";
import type {Asset} from "./assets";
import ModelFiles from "./ModelFiles";

export default function AssetDetails({asset, height, send}: {asset: Asset; height: number; send: Send}) {
  const {title, code, note, icon, color, picture, actions, models = [], remove} = asset;
  return (
    <div className="asset-details" style={{height}}>
      {picture && <img className="asset-picture" src={picture} />}
      <Subject icon={icon} color={color} title={title} note={code} />
      {note !== "" && <span className="note">{note}</span>}
      <div className="asset-actions">
        {actions.map((action, index) => (
          <button
            key={action.title}
            className={index === 0 ? "action primary wide" : "action wide"}
            onClick={() => send(action.command)}
          >
            <Icon name={action.icon} size={12} color={index === 0 ? COLORS.white : COLORS.text} />
            <span>{action.title}</span>
          </button>
        ))}
        {remove !== undefined && (
          <SureButton key={title} className="action wide" sure="Remove for good" onSure={() => send(remove)}>
            <Icon name="remove" size={12} color={COLORS.remove} />
            <span>Remove</span>
          </SureButton>
        )}
      </div>
      {models.length > 1 && <ModelFiles files={models} send={send} />}
    </div>
  );
}
