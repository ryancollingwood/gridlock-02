"""Reads TOML files into dataclasses and says exactly what is wrong when they do not fit."""
import dataclasses
import enum
import tomllib
import types
import typing


class ConfigError(Exception):
    """A configuration that cannot be used. The message names the setting."""


class Box(typing.NamedTuple):
    """A rectangle on the map, in blocks: written [west, north, east, south]."""
    west: float
    north: float
    east: float
    south: float


Place = tuple[float, float]  # written [x, z]: x grows to the east, z to the south


def read(path):
    try:
        with open(path, 'rb') as file:
            return tomllib.load(file)
    except (OSError, tomllib.TOMLDecodeError) as error:
        raise ConfigError(f'{path}: {error}') from error


def parse(kind, value, where):
    """Turns a value from a TOML file into `kind`, a type as in the annotations of a dataclass."""
    origin, args = typing.get_origin(kind), typing.get_args(kind)
    if origin in (typing.Union, types.UnionType):
        return _parse_union(args, value, where)
    if origin is list:
        _expect(isinstance(value, list), where, 'a list', value)
        return [parse(args[0], item, f'{where}[{i}]') for i, item in enumerate(value)]
    if origin is dict:
        _expect(isinstance(value, dict), where, 'a table', value)
        return {key: parse(args[1], item, f'{where}.{key}') for key, item in value.items()}
    if origin is tuple:
        return tuple(_parse_items(args, value, where))
    if kind is Box:
        box = Box(*_parse_items([float] * 4, value, where))
        _expect(box.west < box.east and box.north < box.south, where, 'a box [west, north, east, south]', value)
        return box
    if dataclasses.is_dataclass(kind):
        return _parse_dataclass(kind, value, where)
    if issubclass(kind, enum.Enum):
        names = [member.name.lower() for member in kind]
        _expect(value in names, where, 'one of ' + ', '.join(names), value)
        return kind[value.upper()]
    if kind is float:
        _expect(isinstance(value, (int, float)) and not isinstance(value, bool), where, 'a number', value)
        return value
    _expect(type(value) is kind, where, {int: 'a whole number', str: 'a text', bool: 'true or false'}[kind], value)
    return value


def _expect(fits, where, wanted, value):
    if not fits:
        raise ConfigError(f'{where}: expected {wanted}, found {value!r}')


def _parse_items(kinds, value, where):
    _expect(isinstance(value, list) and len(value) == len(kinds), where, f'a list of {len(kinds)}', value)
    return [parse(kind, item, f'{where}[{i}]') for i, (kind, item) in enumerate(zip(kinds, value))]


def _parse_union(kinds, value, where):
    problems = []
    for kind in kinds:
        if kind is not types.NoneType:
            try:
                return parse(kind, value, where)
            except ConfigError as error:
                problems.append(str(error).removeprefix(f'{where}: '))
    raise ConfigError(f'{where}: ' + ', or '.join(problems))


def _parse_dataclass(kind, value, where):
    _expect(isinstance(value, dict), where, 'a table', value)
    fields = {field.name: field for field in dataclasses.fields(kind)}
    kinds = typing.get_type_hints(kind)
    unknown = [name for name in value if name not in fields]
    if unknown:
        raise ConfigError(f'{where}: unknown setting {", ".join(unknown)}; it can have {", ".join(fields)}')
    missing = [name for name, field in fields.items() if name not in value
               and field.default is dataclasses.MISSING and field.default_factory is dataclasses.MISSING]
    if missing:
        raise ConfigError(f'{where}: missing {", ".join(missing)}')
    parsed = {name: parse(kinds[name], item, f'{where}.{name}') for name, item in value.items()}
    try:
        return kind(**parsed)
    except ValueError as error:  # from __post_init__
        raise ConfigError(f'{where}: {error}') from error
