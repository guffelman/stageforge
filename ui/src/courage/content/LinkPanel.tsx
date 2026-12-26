import table from "../../../game/item_slots.json";
import Picker from "../../controls/Picker";
import Row from "../../controls/Row";
import Section from "../../controls/Section";
import Segments from "../../controls/Segments";
import TextField from "../../controls/TextField";
import type {PlayerStatus, Send} from "../../state/protocol";
import {ITEMS} from "../settings";

const NOTHING = 255;
const QUARTERS = 4;
const PIECES = 5;
const MOST_HEARTS = 20;
const MOST_SEEDS = 50;
const MOST_BOMBS = 60;
const BEFORE_BAGS = 14;
const WALLETS = [300, 600, 1000];
const QUIVERS = [30, 60, 100];
const FULL_LANTERN = 21600;
const PERCENT = 100;

const groups: Record<string, number[]> = {bottle: table.bottle, bombs: table.bombs};
const slots = table.slots.map(({slot, title, items}) => ({
  slot,
  title,
  items: typeof items === "string" ? (groups[items] ?? []) : items,
}));

const itemName = (item: number) => (item === NOTHING ? "Nothing" : (ITEMS[item] ?? `Item ${item}`));

interface NumberProps {
  label: string;
  value: number;
  most: number;
  onChange: (value: number) => void;
}

function NumberRow({label, value, most, onChange}: NumberProps) {
  return (
    <Row label={label}>
      <div className="value">
        <TextField
          value={String(value)}
          onCommit={(text) => {
            const typed = Number(text);
            if (text.trim() !== "" && Number.isFinite(typed)) onChange(Math.max(0, Math.min(most, typed)));
          }}
        />
        <button className="tool-text of-most" onClick={() => onChange(most)}>
          {`of ${most}`}
        </button>
      </div>
    </Row>
  );
}

interface ItemProps {
  label: string;
  value: number;
  items: readonly number[];
  onPick: (item: number) => void;
}

function ItemRow({label, value, items, onPick}: ItemProps) {
  return (
    <Row label={label}>
      <Picker
        value={itemName(value)}
        chosen={String(value)}
        options={items.map((item) => ({key: String(item), title: itemName(item)}))}
        onPick={(key) => onPick(Number(key))}
      />
    </Row>
  );
}

export default function LinkPanel({status: {numbers, items, wolf}, send}: {status: PlayerStatus; send: Send}) {
  const read = (name: string) => numbers[name] ?? 0;
  const set = (name: string, value: number) => send({type: "setNumber", name, value: Math.round(value)});
  const pieces = read("heartPieces");
  const hearts = Math.floor(pieces / PIECES);
  const spare = pieces % PIECES;
  const setHearts = (count: number) => {
    const most = Math.max(1, Math.round(count));
    set("heartPieces", most * PIECES + (most === MOST_HEARTS ? 0 : spare));
    if (read("health") > most * QUARTERS) set("health", most * QUARTERS);
  };
  const bags = [1, 2, 3].filter((bag) => table.bombs.slice(1).includes(items[BEFORE_BAGS + bag] ?? NOTHING));

  return (
    <div className="inspector">
      <Section title="Health and supplies">
        <NumberRow label="Hearts" value={read("health") / QUARTERS} most={hearts} onChange={(value) => set("health", value * QUARTERS)} />
        <NumberRow label="Containers" value={hearts} most={MOST_HEARTS} onChange={setHearts} />
        <NumberRow label="Pieces" value={spare} most={PIECES - 1} onChange={(value) => set("heartPieces", hearts * PIECES + value)} />
        <NumberRow label="Rupees" value={read("rupees")} most={WALLETS[read("wallet")] ?? 0} onChange={(value) => set("rupees", value)} />
        <NumberRow label="Arrows" value={read("arrows")} most={read("mostArrows")} onChange={(value) => set("arrows", value)} />
        <NumberRow label="Seeds" value={read("seeds")} most={MOST_SEEDS} onChange={(value) => set("seeds", value)} />
        {bags.map((bag) => (
          <NumberRow
            key={bag}
            label={`Bombs ${bag}`}
            value={read(`bombs${bag}`)}
            most={MOST_BOMBS}
            onChange={(value) => set(`bombs${bag}`, value)}
          />
        ))}
        <NumberRow
          label="Oil %"
          value={Math.round((read("oil") / FULL_LANTERN) * PERCENT)}
          most={PERCENT}
          onChange={(value) => {
            if (read("mostOil") < FULL_LANTERN) set("mostOil", FULL_LANTERN);
            set("oil", (value / PERCENT) * FULL_LANTERN);
          }}
        />
        <Row label="Wallet">
          <Segments
            options={WALLETS.map((most, wallet) => ({key: wallet, title: String(most)}))}
            value={read("wallet")}
            onPick={(wallet) => set("wallet", wallet)}
          />
        </Row>
        <Row label="Quiver">
          <Segments
            options={QUIVERS.map((most) => ({key: most, title: String(most)}))}
            value={read("mostArrows")}
            onPick={(most) => set("mostArrows", most)}
          />
        </Row>
      </Section>
      <Section title="Outfit">
        <ItemRow label="Clothes" value={read("clothes")} items={table.clothes} onPick={(item) => set("clothes", item)} />
        <ItemRow label="Sword" value={read("sword")} items={[NOTHING, ...table.sword]} onPick={(item) => set("sword", item)} />
        <ItemRow label="Shield" value={read("shield")} items={[NOTHING, ...table.shield]} onPick={(item) => set("shield", item)} />
        <div className="actions">
          <button className="action" onClick={() => send({type: "transform"})}>
            {wolf ? "Turn into a human" : "Turn into a wolf"}
          </button>
        </div>
      </Section>
      <Section title="Items">
        {slots.map(({slot, title, items: choices}) => (
          <ItemRow
            key={slot}
            label={title}
            value={items[slot] ?? NOTHING}
            items={[NOTHING, ...choices]}
            onPick={(item) => send({type: "setItem", slot, item})}
          />
        ))}
      </Section>
    </div>
  );
}
