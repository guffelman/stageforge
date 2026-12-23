export interface Hsv {
  hue: number;
  saturation: number;
  value: number;
}

function hueOf([red, green, blue]: number[], value: number, range: number): number {
  if (range === 0) return 0;
  if (value === red) return ((green - blue) / range + 6) % 6;
  if (value === green) return 2 + (blue - red) / range;
  return 4 + (red - green) / range;
}

export function toHsv(color: string): Hsv {
  const channels = [1, 3, 5].map((at) => parseInt(color.slice(at, at + 2), 16) / 255);
  const value = Math.max(...channels);
  const range = value - Math.min(...channels);
  return {hue: hueOf(channels, value, range) / 6, saturation: value === 0 ? 0 : range / value, value};
}

export function toColor({hue, saturation, value}: Hsv): string {
  const channel = (offset: number) => {
    const place = (offset + hue * 6) % 6;
    const share = value * (1 - saturation * Math.max(0, Math.min(place, 4 - place, 1)));
    return Math.round(share * 255)
      .toString(16)
      .padStart(2, "0");
  };
  return `#${channel(5)}${channel(3)}${channel(1)}`;
}

export const isColor = (text: string) => /^#[0-9a-f]{6}$/i.test(text);
