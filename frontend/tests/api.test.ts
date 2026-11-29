import { describe, it, expect } from 'vitest';
import { rgb, clone, parseInstant } from '../src/api';
describe('frame presentation', () => {
  it('keeps channel order and black', () => {
    expect(rgb([12, 34, 56])).toBe('rgb(12,34,56)');
    expect(rgb(undefined)).toBe('rgb(0,0,0)');
  });
  it('isolates draft', () => {
    const c = { revision: 1, mapping: { indices: [1, 2] } };
    const d = clone(c);
    d.mapping.indices.reverse();
    expect(c.mapping.indices).toEqual([1, 2]);
  });
});

it('requires unambiguous preview instants', () => {
  expect(() => parseInstant('2026-10-25T02:30:00')).toThrow();
  expect(
    parseInstant('2026-10-25T02:30:00+02:00') -
      parseInstant('2026-10-25T02:30:00+01:00'),
  ).toBe(-3600);
});
