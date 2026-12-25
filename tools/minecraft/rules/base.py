"""The interface of a rule."""
import typing


class Rule:
    """One step from the blocks of a world to a city of the game.

    A rule is a dataclass. Its fields are its settings: those of the table `table` in the file of the city. A field without a default has to be there.
    To add a rule, write such a class and put it into RULES in rules/__init__.py, after the rules whose results it needs.
    """
    table: typing.ClassVar[str]

    def apply(self, city):
        """Reads and changes the city. Returns a line for the log."""
        raise NotImplementedError
