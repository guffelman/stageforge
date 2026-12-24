import Icon, {COLORS, type IconName} from "./Icon";

export default function Empty({icon, text, height}: {icon: IconName; text: string; height?: number}) {
  return (
    <div className="empty-state" style={{height}}>
      <Icon name={icon} size={26} color={COLORS.faint} />
      <span>{text}</span>
    </div>
  );
}
