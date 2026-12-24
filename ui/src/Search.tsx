import Icon, {COLORS} from "./Icon";

export default function Search({hint, value, onChange}: {hint: string; value: string; onChange: (value: string) => void}) {
  return (
    <div className="search">
      <Icon name="search" size={12} color={COLORS.faint} />
      <input className="search-input" placeholder={hint} value={value} onChange={(event) => onChange(event.target.value)} />
    </div>
  );
}
