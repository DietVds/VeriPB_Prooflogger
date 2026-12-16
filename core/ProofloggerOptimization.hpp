#include "ProofloggerOptimization.h"
#include "Prooflogger.hpp"

//=================================================================================================

using namespace VeriPB;

// ------------- Conclusion -------------
template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_conclusion_UNSAT_optimization(){
    *proof << "output NONE;\n"
        << "conclusion BOUNDS INF INF;\n"
        << "end pseudo-Boolean proof;\n";
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_conclusion_UNSAT_optimization(const constraintid& hint){
    *proof << "output NONE;\n"
        << "conclusion BOUNDS INF : " << hint << " INF;\n"
        << "end pseudo-Boolean proof;\n";
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_conclusion_OPTIMAL(){
    if(!_found_solution){
        write_conclusion_UNSAT_optimization();
    }
    else{
        *proof << "output NONE;\n"
            << "conclusion BOUNDS " << number_to_string(_best_objective_value) << " " << number_to_string(_best_objective_value) << ";\n"
            << "end pseudo-Boolean proof;\n";
    }
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_conclusion_OPTIMAL(const constraintid& hint){
    if(!_found_solution){
        write_conclusion_UNSAT_optimization();
    }
    else{
        *proof << "output NONE;\n"
            << "conclusion BOUNDS " << number_to_string(_best_objective_value) << " : " << number_to_string(hint) << " " << number_to_string(_best_objective_value) << ";\n"
            << "end pseudo-Boolean proof;\n";
    }    
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
constraintid ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::rup_lower_bound_constraint(){
    VeriPB::Constraint<ObjLit, ObjCoeff, ObjConst> lowerboundconstraint(&objective, _best_objective_value, Comparison::GEQ);
    return rup(lowerboundconstraint);
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_conclusion_BOUNDS(const ObjConst& LB, const ObjConst& UB){
    *proof << "output NONE;\n"
        << "conclusion BOUNDS " << number_to_string(LB) << " " << number_to_string(UB) << ";\n"
        << "end pseudo-Boolean proof;\n";
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_conclusion_BOUNDS(const ObjConst&  LB, const constraintid& hint, const ObjConst&  UB){
    *proof << "output NONE;\n"
        << "conclusion BOUNDS " << number_to_string(LB) << " : " << number_to_string(hint) << " " << number_to_string(UB) << ";\n"
        << "end pseudo-Boolean proof;\n";
}

// ------------- Objective function manipulation -------------

template<typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_comment_objective_function()
{
    if(!_comments) return;

    *proof << "% f = ";
    for (size_t i = 0; i < objective.size(); i++)
        write_weighted_literal(objective.literal(i), objective.coefficient(i));
    if(objective.constant() != 0)
        *proof << " + " << number_to_string(objective.constant());
    
    if(_found_solution)
        *proof << "; Current best solution: " << number_to_string(_best_objective_value);
    else 
        *proof << "; No solution found yet.";
    *proof << "\n";
}


template<typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::check_model_improving_constraint(const constraintid& cxnid){
    assert(_found_solution);

    VeriPB::Constraint<ObjLit, ObjCoeff, ObjConst> mic(&objective, _best_objective_value-1, Comparison::LEQ);
    
    if(cxnid == undefcxn)
        check_constraint_exists(mic);
    else 
        equals_rule(mic, cxnid);
}

template<typename ObjLit, typename ObjCoeff, typename ObjConst>
ObjConst ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::get_best_objective_value(){
    return _best_objective_value;
}

// ------------- Solution improving -------------

/// @brief Calculate the objective value of the objective stored in VeriPBProoflogger for a model. This function uses the optimistic assumption that the literals are sorted.
/// @param model Vector of assignments to literals.
/// @return Objective value for model.
// TODO-Dieter: Add example of using lbools.
template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <typename TModel>
ObjConst ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::calculate_objective_value(const TModel& model)
{
    ObjConst objective_value = objective.constant();
    ModelValue v;
    for (size_t i = 0; i < objective.size(); i++)
    {
        ObjLit objlit = objective.literal(i);
        v = model_value(variable(objlit), model, i==0);
        if ((v == ModelValue::True) != is_negated(objlit))
        {
            #ifdef NONUMBERCONVERSION
                objective_value += objective.coefficient(i); 
            #else
                objective_value += convert_number<ObjCoeff, ObjConst>(objective.coefficient(i));
            #endif
        }
        else if(v == ModelValue::Undef){
            flush_proof();
            throw std::out_of_range("[CalculateObjectiveValue] Objective literal " + _varMgr->literal_to_string(toVeriPbLit(objlit)) + " not assigned a value." );
        }
    }
    return objective_value;
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <typename TModel>
constraintid ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::log_solution(const TModel& model, const ObjConst objective_value, const bool derive_excluding_constraint, const bool only_original_variables_necessary, const bool log_as_comment)
{
    if(log_as_comment && !_comments) return get_model_improving_constraint();
    bool first_solution = !_found_solution;
#ifndef NOLIBCOMMENTS
    write_comment("Log solution with objective value " + VeriPB::number_to_string(objective_value));
#endif
    _log_solution(model, (derive_excluding_constraint ? "soli" : "sol"), only_original_variables_necessary, log_as_comment);
    
    if(!log_as_comment){ // Veripb automatically adds an improvement constraint so counter needs to be incremented
        if(derive_excluding_constraint)
            _model_improvement_constraint = ++_constraint_counter;

        if(objective_value < _best_objective_value || first_solution){
            _best_objective_value = objective_value;
        }
    }

    return get_model_improving_constraint(); 
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <class TModel>
constraintid ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::log_solution(const TModel& model, const bool derive_excluding_constraint, const bool only_print_original_variables,  const bool log_as_comment){
    bool first_solution = !_found_solution;
    
    _log_solution(model, (derive_excluding_constraint ? "soli" : "sol"), only_print_original_variables, log_as_comment);
    
    if(log_as_comment){
        return _model_improvement_constraint;
    }
    else{
        if(derive_excluding_constraint)
            _model_improvement_constraint = ++_constraint_counter;

        ObjConst objVal = calculate_objective_value(model);
#ifndef NOLIBCOMMENTS
        write_comment("Current solution: " + number_to_string(objVal) + " _best_objective_value: " + number_to_string(_best_objective_value));
#endif
        if(objVal < _best_objective_value || first_solution){
            _best_objective_value = objVal;
            return _model_improvement_constraint;
        }
        else{
            return undefcxn;
        }
    }
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <class TModel>
constraintid ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::log_solution_if_improving(const TModel &model, const bool derive_excluding_constraint, bool only_original_variables_necessary, bool log_nonimproving_solution_as_comment)
{
    bool first_solution = !_found_solution;
    ObjConst currentobjective_value = calculate_objective_value(model);
    if (currentobjective_value < _best_objective_value || first_solution)
    {
#ifndef NOLIBCOMMENTS
        if(_comments){
            write_comment_objective_function();
            write_comment("Objective update from " + number_to_string(_best_objective_value) + " to " + number_to_string(currentobjective_value));
        }
#endif
        log_solution(model, currentobjective_value, derive_excluding_constraint, only_original_variables_necessary, false);
    }
    else if(_comments && log_nonimproving_solution_as_comment){
        log_solution(model, currentobjective_value, derive_excluding_constraint, only_original_variables_necessary, true);
    }

    return get_model_improving_constraint();
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
constraintid ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::get_model_improving_constraint()
{
    return _model_improvement_constraint;
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::update_model_improving_constraint(const constraintid& newmic){
    _model_improvement_constraint = newmic;
#ifndef NOLIBCOMMENTS
    if(_comments)
        write_comment("Model improving constraint: " + number_to_string(newmic));
#endif
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::store_lower_bound_constraint(const constraintid& lowerboundconstraint){
    _lower_bound_constraint = lowerboundconstraint;
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
constraintid ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::get_lower_bound_constraint(){
    return _lower_bound_constraint;
}
// ------------- Objective update -------------

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_objective_update(){
    *proof << "obju new";
    for (size_t i = 0; i < objective.size(); i++)
        write_weighted_literal(objective.literal(i), objective.coefficient(i));
    // The constant is part of the OPB expression's grammar, not optional
    // decoration: "obju new ;" (with nothing between "new" and ";", or
    // just a bare space) is a syntax error, since the parser expects at
    // least one number token. Writing it unconditionally when there are
    // no terms covers the previously-broken size==0 && constant==0 case
    // (a completely empty objective) by writing an explicit "0".
    if(objective.constant() != 0 || objective.size() == 0)
        write_number(objective.constant(), proof);
    *proof << ";\n";
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <class TLinTerm>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_objective_update_diff(TLinTerm& oldObj, TLinTerm& newObj){
    *proof << "obju diff";
    for(size_t i = 0; i < size(oldObj); i++){
        *proof << " -";
        write_number(coefficient(oldObj,i), proof, false);
        _varMgr->write_literal(literal(oldObj, i), proof, true);
    }
    for(size_t i = 0; i < size(newObj); i++){
        write_number(coefficient(newObj, i),  proof);
        _varMgr->write_literal(literal(newObj, i), proof, true);
    }

    ObjConst n = get_constant(newObj), m = get_constant(oldObj);
    if(n != m)
        write_number(n-m, proof, true);
    *proof << ";\n";
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <class TLit>
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_objective_update_diff_for_literal(TLit& literal_to_remove, ObjCoeff weight, ObjConst constant_for_lit, bool write_update_model_improving_constraint){
#ifndef NOLIBCOMMENTS
    write_comment("writeobjective_update_diff_for_literal. Weight = " + number_to_string(weight));
#endif
    *proof << "obju diff -";
    write_number(weight, proof, false);
    _varMgr->write_literal(literal_to_remove, proof, true);
    if(constant_for_lit > 0){
        write_number(constant_for_lit, proof, true);
        objective.add_constant(constant_for_lit);
    }
    *proof << ";\n";

    if(write_update_model_improving_constraint && get_model_improving_constraint() != 0){
#ifndef NOLIBCOMMENTS
        write_comment("Update model-improving constraint:");
#endif
        if(constant_for_lit > 0)
            rup_unit_clause(literal_to_remove, false);

        _cpder->start_from_constraint(get_model_improving_constraint());
        
        if(constant_for_lit > 0){
            _cpder->add_constraint(-1, weight);
        }
        else{
            _cpder->add_literal_axiom(literal_to_remove, weight);
        }
        constraintid cxn = _cpder->end();
        update_model_improving_constraint(cxn);
    }
}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
template <class TLit> 
void ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::write_objective_update_diff_literal_replacement(TLit& literal_to_remove, TLit& literal_to_add, ObjCoeff weight, bool write_update_model_improving_constraint){
    *proof << "obju diff -";
    write_number(weight, proof, false);
    _varMgr->write_literal(literal_to_remove, proof, true);
    write_number(weight, proof);
    _varMgr->write_literal(literal_to_add, proof, true);
    *proof << ";\n";

    if(write_update_model_improving_constraint && get_model_improving_constraint() != 0){
#ifndef NOLIBCOMMENTS
        write_comment("Update model-improving constraint:");
#endif
        constraintid cxn_newlit_leq_oldlit = rup_binary_clause(neg(literal_to_add), literal_to_remove);
        
        _cpder->start_from_constraint(get_model_improving_constraint());
        _cpder->add_constraint(cxn_newlit_leq_oldlit, weight);
        constraintid cxn = _cpder->end();
        update_model_improving_constraint(cxn);
    }
}

// ------------- Constructor -------------

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::ProofloggerOpt(const std::string& prooffile, VarManager* varMgr) :
    Prooflogger(prooffile, varMgr)
{}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::ProofloggerOpt(const std::string& prooffile, VarManager* varMgr, int n_orig_constraints, bool keep_original_formula, bool comments) :
    Prooflogger(prooffile, varMgr, n_orig_constraints, keep_original_formula, comments)
{}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::ProofloggerOpt(std::ostream* proofstream, VarManager* varMgr) :
    Prooflogger(proofstream, varMgr)
{}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::ProofloggerOpt(std::ostream* proofstream, VarManager* varMgr, int n_orig_constraints, bool keep_original_formula, bool comments) :
    Prooflogger(proofstream, varMgr, n_orig_constraints, keep_original_formula, comments)
{}

template <typename ObjLit, typename ObjCoeff, typename ObjConst>
ProofloggerOpt<ObjLit, ObjCoeff, ObjConst>::~ProofloggerOpt()
{}