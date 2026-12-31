import Icon, {COLORS, tint} from "../controls/Icon";
import type {Module} from "../state/protocol";

const HUES = [COLORS.door, COLORS.stage, COLORS.area, COLORS.path, COLORS.actor, COLORS.water];

interface Props {
  module: Module;
  chosen: boolean;
  onPick?: () => void;
  onAllow: () => void;
}

export const keyOf = ({plugin, id}: Module) => `${plugin}/${id}`;

function hueOf(key: string) {
  const sum = [...key].reduce((total, letter) => total + letter.charCodeAt(0), 0);
  return HUES[sum % HUES.length];
}

export function ModuleReason({module}: {module: Module}) {
  switch (module.state) {
    case "ready": return null;
    case "needsConsent": return <span className="module-reason">Runs its own code on this computer. Allow it only if you trust where it comes from, then start Stageforge again</span>;
    case "needsRestart": return <span className="module-reason">Allowed. Close Stageforge and start it again to use it</span>;
    default: return <span className={module.state === "failed" ? "module-reason bad" : "module-reason"}>{module.reason}</span>;
  }
}

export default function ModuleCard({module, chosen, onPick, onAllow}: Props) {
  const color = onPick === undefined ? COLORS.faint : hueOf(module.id);
  const kind = [onPick === undefined ? "still" : "", chosen ? "on" : ""].filter(Boolean).join(" ");
  return (
    <div className={`module-card ${kind}`} onClick={onPick}>
      <div className="module-letter" style={{color, background: tint(color)}}>{module.title.slice(0, 1).toUpperCase()}</div>
      <div className="module-about">
        <div className="module-line">
          <span className="module-title">{module.title}</span>
          {module.version !== "" && <span className="quiet">{module.version}</span>}
        </div>
        {module.about !== "" && <span className="quiet">{module.about}</span>}
        <ModuleReason module={module} />
      </div>
      {module.state === "needsConsent" && <button className="action" onClick={onAllow}>Allow its code</button>}
      {onPick !== undefined && <Icon name="open" size={14} color={COLORS.quiet} />}
    </div>
  );
}
