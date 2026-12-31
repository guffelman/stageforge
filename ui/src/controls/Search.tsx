import type {CrElement} from "@getcreact/creact";
import {useEffect, useRef} from "react";

import Icon, {COLORS} from "./Icon";

export default function Search({hint, value, focused = false, onChange}: {hint: string; value: string; focused?: boolean; onChange: (value: string) => void}) {
  const field = useRef<CrElement>(null);
  useEffect(() => {
    if (focused) field.current?.focus();
  }, []);
  return (
    <div className="search">
      <Icon name="search" size={12} color={COLORS.faint} />
      <input ref={field} className="search-input" placeholder={hint} value={value} onChange={(event) => onChange(event.target.value)} />
    </div>
  );
}
