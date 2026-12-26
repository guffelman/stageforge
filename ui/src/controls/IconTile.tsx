import Icon, {tint, type IconName} from "./Icon";

interface Props {
  icon: IconName;
  color: string;
  size?: number;
}

export default function IconTile({icon, color, size = 32}: Props) {
  return (
    <div className="icon-tile" style={{width: size, height: size, background: tint(color)}}>
      <Icon name={icon} size={size * 0.55} color={color} />
    </div>
  );
}
