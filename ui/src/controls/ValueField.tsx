import type {OptionValue} from "../state/protocol";
import OnOff from "./OnOff";
import TextField from "./TextField";

export default function ValueField({value, onChange}: {value: OptionValue; onChange: (value: OptionValue) => void}) {
  if (typeof value === "boolean") return <OnOff on={value} onChange={onChange} />;
  return (
    <TextField
      value={String(value)}
      onCommit={(text) => {
        if (typeof value === "string") onChange(text.trim());
        else if (text.trim() !== "" && Number.isFinite(Number(text))) onChange(Number(text));
      }}
    />
  );
}
