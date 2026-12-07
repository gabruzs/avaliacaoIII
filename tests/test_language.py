import re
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
        self.assertEqual(result.returncode, 1, result.stderr)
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

    @unittest.skipUnless(Path("/dev/full").exists(), "requer /dev/full")
    def test_fails_when_stdout_cannot_be_written(self):
        with open("/dev/full", "wb") as output:
            result = subprocess.run(
                [EXECUTABLE],
                input='print "resultado"\n',
                stdout=output,
                stderr=subprocess.PIPE,
                text=True,
                timeout=5,
            )
        self.assertEqual(result.returncode, 1)
        self.assertIn("falha ao gravar a saída", result.stderr)

    def test_print_handles_many_arguments(self):
        arguments = [str(i) for i in range(20000)]
        self.assert_success("print " + ",".join(arguments), " ".join(arguments) + "\n")

    def test_print_does_not_emit_a_partial_line_on_error(self):
        self.assert_failure('print "resultado", 1 / 0', "Linha 1: divisão por zero")
        self.assert_failure('print 1,', "Linha 1:")
        self.assert_failure('print "texto aberto', "Linha 1:")
        self.assert_failure('print "valor", (ausente)', "variável 'ausente' não definida")

    def test_lexical_errors_identify_the_invalid_token(self):
        self.assert_failure("a = 1\nprint @", "caractere inválido")
        for malformed in ('"aberto', r'"escape \q"', '"a\\'):
            with self.subTest(malformed=malformed):
                self.assert_failure("a = 1\nprint " + malformed, "texto inválido")

    def test_math_functions_and_arithmetic(self):
        self.assert_success(
            'r = sqrt(2)\nprint pow(r, 2), sqrt(pow(3 + 1, 2)), 2 + 3 * 4, 8 / 2 / 2',
            "2 4 14 2\n",
        )

    def test_numeric_literal_range(self):
        self.assert_success("print 1e-310 / 1e-310, -1e-310 / 1e-310", "1 -1\n")
        self.assert_failure("print 1e900", "número fora da faixa")
        self.assert_failure("print 1e-900", "número fora da faixa")

    def test_math_function_errors(self):
        self.assert_failure("print sqrt(-1)", "Linha 1: sqrt exige")
        self.assert_failure("print pow(-1, .5)", "Linha 1: resultado numérico")
        self.assert_failure("print pow(2)", "Linha 1:")

    def test_if_executes_only_the_following_statement(self):
        self.assert_success(
            "a = 2\nif a > 1\na = a + 3\nif (a == 5)\nprint a\n"
            "if a < 0\nprint bloqueado\nprint mais_um",
            "5\nmais_um\n",
        )

    def test_if_skips_evaluation_when_false(self):
        self.assert_success(
            "a = 2\nif 0\na = ausente + 1\nif 1 > 2\nprint sqrt(-1), 1 / 0\nprint a",
            "2\n",
        )

    def test_if_supports_comparisons_and_numeric_conditions(self):
        for condition in ("2 == 2", "2 != 1", "1 < 2", "2 <= 2", "2 > 1", "2 >= 2", "-2"):
            with self.subTest(condition=condition):
                self.assert_success(f"if {condition}\nprint passou", "passou\n")

        for condition in ("2 == 1", "2 != 2", "2 < 1", "2 <= 1", "1 > 2", "1 >= 2", "0"):
            with self.subTest(condition=condition):
                self.assert_success(f"if {condition}\nprint bloqueado")

    def test_if_reports_errors_in_condition_and_active_statement(self):
        self.assert_failure("if ausente > 0\nprint bloqueado", "Linha 1: variável 'ausente'")
        self.assert_failure("if 1\nprint 1 / 0", "Linha 2: divisão por zero")

    def test_if_requires_one_valid_assignment_or_print(self):
        self.assert_failure("if 1\n", "Linha 2:")
        self.assert_failure("if 1\nif 1\nprint inválido", "Linha 2:")
        self.assert_failure("if 0\nprint 2 +\n", "Linha 2:")
        self.assert_failure("if 0\n2 + 2\n", "Linha 2:")
        self.assert_failure("if 1\nprint ok\nelse\nprint inválido", "Linha 3:", "ok\n")

    def test_readme_example_matches_the_documented_output(self):
        repository = Path(__file__).resolve().parents[1]
        example_path = repository / "examples" / "programa.txt"
        readme = (repository / "README.md").read_text(encoding="utf-8")
        example = readme.split("## Exemplo\n", 1)[1]
        expected = re.search(r"```text\n(.*?)```", example, re.DOTALL)
        self.assertIsNotNone(expected)

        result = subprocess.run(
            [EXECUTABLE, example_path], text=True, capture_output=True, timeout=5
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, expected.group(1))
        self.assertEqual(result.stderr, "")


    def test_reads_program_from_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "programa.txt"
            path.write_bytes(b"a = .5e1\r\nb = +(a + 2.)\rprint b")
            result = subprocess.run(
                [EXECUTABLE, path], text=True, capture_output=True, timeout=5
            )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "7\n")

    def test_rejects_multiple_input_files(self):
        result = subprocess.run(
            [EXECUTABLE, "primeiro", "segundo"], text=True, capture_output=True, timeout=5
        )
        self.assertEqual(result.returncode, 1)
        self.assertIn("Uso:", result.stderr)
        self.assertEqual(result.stdout, "")

    def test_reports_missing_input_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "ausente.txt"
            result = subprocess.run(
                [EXECUTABLE, path], text=True, capture_output=True, timeout=5
            )
        self.assertEqual(result.returncode, 1)
        self.assertIn(str(path), result.stderr)
        self.assertEqual(result.stdout, "")


if __name__ == "__main__":
    unittest.main()
