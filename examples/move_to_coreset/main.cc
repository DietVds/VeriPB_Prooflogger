// g++ -std=c++20 -I../../core main.cc -o example
// ./example > proof.pbp && veripb instance.opb proof.pbp
#include "Prooflogger.hpp"

int main() {
    VeriPB::VarManager vars;
    vars.set_number_original_variables(11);
    std::ostringstream proof;
    VeriPB::Prooflogger logger(&proof, &vars, 1);
    logger.write_proof_header();

    // Both clauses follow from x1. Promote the older clause first.
    VeriPB::Clause<VeriPB::Lit> first, second;
    first.add_literal(VeriPB::create_literal({11}, false));
    first.add_literal(VeriPB::create_literal({1}, false));
    second.add_literal(VeriPB::create_literal({2}, true));
    second.add_literal(VeriPB::create_literal({1}, false));
    logger.rup(first);
    logger.rup(second);
    logger.move_to_coreset(first);

    logger.set_keep_original_formula_on();
    const auto before = proof.str();
    logger.move_to_coreset(second);
    assert(proof.str() == before);
    logger.move_to_coreset(second, true);
    assert(logger.get_constraint_counter() == 3);

    // VeriPB rejects delc unless the original IDs are now in the core.
    proof << "delc 2 3;\n";
    logger.write_conclusion_NONE();
    std::cout << proof.str();
}
