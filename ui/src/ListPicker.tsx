import Picker, {type Option} from "./Picker";

interface Props {
  options: readonly Option[];
  value: string;
  empty: string;
  onPick: (key: string) => void;
}

export default function ListPicker({options, value, empty, onPick}: Props) {
  const title = options.find(({key}) => key === value)?.title ?? empty;
  return <Picker value={title} chosen={value} options={options} onPick={onPick} />;
}
