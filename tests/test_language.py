import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

EXECUTABLE = Path(sys.argv.pop(1)).resolve()


class LanguageTests(unittest.TestCase):
    def run_program(self, source):
        return subprocess.run(
            [EXECUTABLE], input=source, text=True, capture_output=True, timeout=5
        )

    def assert_success(self, source, output=""):
        result = self.run_program(source)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, output)
        self.assertEqual(result.stderr, "")

    def assert_failure(self, source, message, output=""):
        result = self.run_program(source)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(message, result.stderr)
        self.assertEqual(result.stdout, output)

    def test_assigns_and_updates_variables(self):
        self.assert_success("a = 2\nb = a + 1\na = b * -2\nx = 1 / (a + 7)")

    def test_respects_arithmetic_precedence(self):
        self.assert_success("x = 1 / (2 + 3 * 4 - 13)\ny = 1 / (8 / 2 / 2 - 3)\n")

    def test_division_by_zero_reports_line(self):
        self.assert_failure("a = 2\nb = a / (3 - 3)\n", "Linha 2: divisão por zero")

    def test_unknown_variable_in_expression_reports_line(self):
        self.assert_failure("a = ausente + 1", "Linha 1: variável 'ausente' não definida")

    def test_syntax_error_reports_line(self):
        self.assert_failure("a = 5\n\nb = 1 +", "Linha 3:")

    def test_empty_input_and_blank_lines(self):
        self.assert_success("")
        self.assert_success("\n  \n")

    def test_prints_mixed_arguments_and_updates(self):
        self.assert_success(
            'a = 9\nprint "Valor =", a, (a + 3) / 2, aprovado\n'
            'a = a - 2\nprint a',
            "Valor = 9 6 aprovado\n7\n",
        )

    def test_prints_literal_text_and_escapes(self):
        self.assert_success(
            r'print "Olá, \"mundo\"!", "", "a\tb", "x\\y"',
            'Olá, "mundo"!  a\tb x\\y\n',
        )

    def test_print_handles_many_arguments(self):
        arguments = [str(i) for i in range(20000)]
        self.assert_success("print " + ",".join(arguments), " ".join(arguments) + "\n")

    def test_print_does_not_emit_a_partial_line_on_error(self):
        self.assert_failure('print "resultado", 1 / 0', "Linha 1: divisão por zero")
        self.assert_failure('print 1,', "Linha 1:")
        self.assert_failure('print "texto aberto', "Linha 1:")
        self.assert_failure('print "valor", (ausente)', "variável 'ausente' não definida")

    def test_math_functions_and_arithmetic(self):
        self.assert_success(
            'r = sqrt(2)\nprint pow(r, 2), sqrt(pow(3 + 1, 2)), 2 + 3 * 4, 8 / 2 / 2',
            "2 4 14 2\n",
        )

    def test_math_function_errors(self):
        self.assert_failure("print sqrt(-1)", "Linha 1: sqrt exige")
        self.assert_failure("print pow(-1, .5)", "Linha 1: resultado numérico")
        self.assert_failure("print pow(2)", "Linha 1:")

    def test_reads_program_from_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "programa.txt"
            path.write_bytes(b"a = .5e1\r\nb = +(a + 2.)")
            result = subprocess.run(
                [EXECUTABLE, path], text=True, capture_output=True, timeout=5
            )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "")


if __name__ == "__main__":
    unittest.main()
