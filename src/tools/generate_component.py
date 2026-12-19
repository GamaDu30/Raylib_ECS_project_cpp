import os
import re
import sys
from pathlib import Path, PureWindowsPath


CPP_KEYWORDS = set("""
alignas alignof and and_eq asm auto bitand bitor bool break case catch char
char8_t char16_t char32_t class compl concept const consteval constexpr constinit
const_cast continue co_await co_return co_yield decltype default delete do double
dynamic_cast else enum explicit export extern false float for friend goto if inline
int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private
protected public register reinterpret_cast requires return short signed sizeof
static static_assert static_cast struct switch template this thread_local throw
true try typedef typeid typename union unsigned using virtual void volatile
wchar_t while xor xor_eq
""".split())


def generate_component_class(name, subpath):
    if (not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", name) or "__" in name
            or name in CPP_KEYWORDS or PureWindowsPath(name).is_reserved()):
        raise ValueError(f"Nom de classe invalide ou réservé : {name}")

    base_path = Path(__file__).resolve().parents[1]
    relative = PureWindowsPath(subpath)
    if relative.anchor or any(":" in part or part.endswith((".", " "))
                              for part in relative.parts):
        raise ValueError("Chemin relatif attendu sous src, sans '..'.")

    # VS Code fournit le dossier relatif à la racine du projet.
    parts = relative.parts
    if parts and parts[0] == "src":
        parts = parts[1:]
    target_path = base_path.joinpath(*parts).resolve()
    if not target_path.is_relative_to(base_path):
        raise ValueError("Le dossier cible sort de src.")

    hpp_path = target_path / f"{name}.hpp"
    cpp_path = target_path / f"{name}.cpp"
    for path in (hpp_path, cpp_path):
        if os.path.lexists(path):
            raise FileExistsError(f"Fichier déjà présent : {path}")

    hpp_content = f"""#pragma once

#include "components/Component.hpp"

class {name} : public Component<{name}>
{{
protected:
    void OnUpdate() override;

public:
    void Init(GameObject *owner) override;
    void Destroy() override;
}};
"""

    cpp_content = f"""#include "{name}.hpp"

void {name}::Init(GameObject *owner)
{{
    Component<{name}>::Init(owner);
    // Custom init
}}

void {name}::OnUpdate()
{{
    // Custom update
}}

void {name}::Destroy()
{{
    // Custom destroy
    Component<{name}>::Destroy();
}}
"""

    target_path.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for path, content in ((hpp_path, hpp_content), (cpp_path, cpp_content)):
            with path.open("x", encoding="utf-8") as output:
                created.append(path)
                output.write(content)
    except OSError:
        # Si la seconde création échoue, conserver tout fichier préexistant.
        for path in created:
            path.unlink(missing_ok=True)
        raise

    print(f"Fichiers générés dans {target_path}: {name}.hpp, {name}.cpp")

if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python generate_component.py NomClasse chemin/relatif")
    try:
        generate_component_class(sys.argv[1], sys.argv[2])
    except (ValueError, OSError, RuntimeError) as error:
        sys.exit(f"Erreur : {error}")
