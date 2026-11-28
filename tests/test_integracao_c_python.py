import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

from contexto_c import (
    extrair_alergias,
    formatar_contexto_para_prompt,
    verificar_conflito_alergia,
)

REPO_DIR = Path(__file__).resolve().parent.parent
BINARIO_C = REPO_DIR / "medai_c"
BRIDGE_SCRIPT = REPO_DIR / "bridge_medai.py"


class TestContextoCUnitario(unittest.TestCase):
    def test_extrair_alergias_e_conflitos(self) -> None:
        contexto = {
            "medico": {"nome": "Dr. Lucas", "crm": "CRM-GO 12345", "especialidade": "Clinica"},
            "paciente": {
                "nome": "Joao",
                "idade": 40,
                "sexo": "Masculino",
                "alergias": "Penicilina; Dipirona, Nenhuma",
                "medicamentos_em_uso": "Losartana 50mg",
                "historico": "Hipertenso",
            },
        }
        self.assertEqual(extrair_alergias(contexto), ["Penicilina", "Dipirona"])
        self.assertEqual(
            verificar_conflito_alergia("Amoxicilina - Classe: PENICILINA DE AMPLO ESPECTRO", contexto),
            ["Penicilina"],
        )
        self.assertEqual(verificar_conflito_alergia("Paracetamol 500mg", contexto), [])

        prompt = formatar_contexto_para_prompt(contexto)
        self.assertIn("Dr. Lucas", prompt)
        self.assertIn("Penicilina, Dipirona", prompt)
        self.assertIn("CONTRAINDICACAO CRITICA", prompt)


class TestIntegracaoCPython(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        build = subprocess.run(
            ["make"],
            cwd=REPO_DIR,
            capture_output=True,
            text=True,
            check=False,
        )
        if build.returncode != 0:
            raise RuntimeError(f"Falha ao compilar medai_c:\n{build.stdout}\n{build.stderr}")
        if not BINARIO_C.is_file():
            raise RuntimeError(f"Binario esperado nao encontrado: {BINARIO_C}")

    def _rodar_c(self, cwd: Path, entradas: list[str]) -> subprocess.CompletedProcess[str]:
        env = os.environ.copy()
        env["MEDAI_BRIDGE_SCRIPT"] = str(BRIDGE_SCRIPT)
        env["MEDAI_MODO"] = "offline"
        payload = "\n".join(entradas) + "\n"
        return subprocess.run(
            [str(BINARIO_C)],
            cwd=cwd,
            input=payload,
            env=env,
            capture_output=True,
            text=True,
            timeout=30,
            check=False,
        )

    def test_seed_login_e_listagem_pacientes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            workdir = Path(tmp)
            res = self._rodar_c(
                workdir,
                [
                    "1",
                    "dr_lucas",
                    "senha_errada",
                    "1",
                    "dr_lucas",
                    "1234",
                    "1",
                    "0",
                    "0",
                ],
            )
            self.assertEqual(res.returncode, 0, res.stderr)
            self.assertIn("Credenciais invalidas.", res.stdout)
            self.assertIn("Bem-vindo(a), Dr. Lucas Cristiano!", res.stdout)
            self.assertIn("Joao Silva", res.stdout)
            self.assertIn("Maria Oliveira", res.stdout)
            self.assertTrue((workdir / "c_data" / "medicos.dat").is_file())
            self.assertTrue((workdir / "c_data" / "pacientes.dat").is_file())

    def test_cadastro_persistencia_e_sessao_web_json_escapado(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            workdir = Path(tmp)
            # 1a execucao: cadastra medico, faz login, cadastra paciente com aspas e barra, publica JSON
            res1 = self._rodar_c(
                workdir,
                [
                    "2",
                    "dra_ana",
                    "segredo",
                    "Dra. Ana Paula",
                    "CRM-GO 99999",
                    "Cardiologia",
                    "1",
                    "dra_ana",
                    "segredo",
                    "2",
                    "Carlos Eduardo",
                    "999.888.777-66",
                    "54",
                    "Masculino",
                    'Dipirona; "Sulfa"',
                    "Atenolol 25mg",
                    'Paciente com historico \\ "complexo"',
                    "7",
                    "3",
                    "0",
                    "0",
                ],
            )
            self.assertEqual(res1.returncode, 0, res1.stderr)
            self.assertIn("Medico cadastrado com sucesso!", res1.stdout)
            self.assertIn('Paciente "Carlos Eduardo" cadastrado com ID 3.', res1.stdout)

            json_path = workdir / "runtime" / "contexto_sessao.json"
            self.assertTrue(json_path.is_file())
            dados = json.loads(json_path.read_text(encoding="utf-8"))
            self.assertEqual(dados["origem"], "MedAI-C")
            self.assertEqual(dados["medico"]["usuario"], "dra_ana")
            self.assertEqual(dados["paciente"]["nome"], "Carlos Eduardo")
            self.assertEqual(dados["paciente"]["alergias"], 'Dipirona; "Sulfa"')
            self.assertEqual(dados["paciente"]["historico"], 'Paciente com historico \\ "complexo"')

            # 2a execucao: confirma persistencia binaria e remove sessao web pela opcao 8
            res2 = self._rodar_c(
                workdir,
                [
                    "1",
                    "dra_ana",
                    "segredo",
                    "3",
                    "carlos",
                    "8",
                    "0",
                    "0",
                ],
            )
            self.assertEqual(res2.returncode, 0, res2.stderr)
            self.assertIn("Carlos Eduardo", res2.stdout)
            self.assertIn("Sessao Web encerrada", res2.stdout)
            self.assertFalse(json_path.exists())

    def test_ponte_c_para_python_offline_com_alerta_alergia_e_limpeza(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            workdir = Path(tmp)
            # Paciente 2 (Maria Oliveira) tem alergia declarada a "Dipirona; AAS"
            res = self._rodar_c(
                workdir,
                [
                    "1",
                    "dr_lucas",
                    "1234",
                    "6",
                    "2",
                    "dor de cabeca forte dipirona",
                    "0",
                    "0",
                ],
            )
            self.assertEqual(res.returncode, 0, res.stderr)
            self.assertIn("MEDAI PYTHON BRIDGE | CONTEXTO RECEBIDO DO MODULO C", res.stdout)
            self.assertIn("Maria Oliveira", res.stdout)
            self.assertIn("ALERTA DE ALERGIA: Dipirona", res.stdout)
            self.assertIn("SYSTEM PROMPT ENRIQUECIDO PREPARADO PARA OS AGENTES", res.stdout)
            # A ponte em C deve remover o arquivo temporario apos o Python encerrar
            self.assertFalse((workdir / "runtime" / "contexto_sessao.json").exists())


if __name__ == "__main__":
    unittest.main()
