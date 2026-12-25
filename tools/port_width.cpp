// The half of tools/port_width.py that reads the syntax trees, templates as
// they're used among them: one line a place, KIND FILE LINE FROM TO, and the
// first part that differs.
#include <clang/AST/ASTConsumer.h>
#include <clang/AST/ASTContext.h>
#include <clang/AST/ParentMapContext.h>
#include <clang/AST/RecordLayout.h>
#include <clang/AST/RecursiveASTVisitor.h>
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Frontend/FrontendAction.h>
#include <clang/Tooling/Tooling.h>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

using namespace clang;

struct Place {
    uint64_t at, size;
    bool address;
    bool operator==(const Place &other) const
    {
        return at == other.at && size == other.size && address == other.address;
    }
};

class Reader : public RecursiveASTVisitor<Reader> {
public:
    explicit Reader(ASTContext &context) : context(context) {}
    bool shouldVisitTemplateInstantiations() const { return true; }
    bool shouldVisitImplicitCode() const { return false; }

    // --- types --------------------------------------------------------------------------

    static QualType bare(QualType type) { return type.getCanonicalType().getUnqualifiedType(); }

    // Where a type's words are, how large, and whether they're addresses
    void places(QualType type, uint64_t at, std::vector<Place> &out)
    {
        type = bare(type);
        if (out.size() > 4000)
            return;
        if (const ConstantArrayType *array = context.getAsConstantArrayType(type)) {
            uint64_t size = context.getTypeSizeInChars(array->getElementType()).getQuantity();
            for (uint64_t i = 0; i < std::min<uint64_t>(array->getSize().getZExtValue(), 64); i++)
                places(array->getElementType(), at + i * size, out);
            return;
        }
        const CXXRecordDecl *record = type->getAsCXXRecordDecl();
        if (!record) {
            if (!type->isIncompleteType() && !type->isFunctionType() && !type->isDependentType())
                out.push_back({at, (uint64_t)context.getTypeSizeInChars(type).getQuantity(), is_address(type)});
            return;
        }
        record = record->getDefinition();
        if (!record || record->isDependentType() || record->isInvalidDecl())
            return;
        const ASTRecordLayout &layout = context.getASTRecordLayout(record);
        if (layout.hasOwnVFPtr())
            out.push_back({at, 8, true});
        for (const CXXBaseSpecifier &base : record->bases()) {
            const CXXRecordDecl *of = base.getType()->getAsCXXRecordDecl();
            if (of && !base.isVirtual())
                places(base.getType(), at + layout.getBaseClassOffset(of).getQuantity(), out);
        }
        for (const FieldDecl *field : record->fields())
            if (!field->isBitField())
                places(field->getType(), at + layout.getFieldOffset(field->getFieldIndex()) / 8, out);
    }
    static bool is_address(QualType type)
    {
        return type->isPointerType() || type->isReferenceType() || type->isMemberPointerType();
    }
    const std::vector<Place> &places_of(QualType type)
    {
        auto found = known.find(bare(type).getAsOpaquePtr());
        if (found != known.end())
            return found->second;
        std::vector<Place> out;
        places(type, 0, out);
        return known[bare(type).getAsOpaquePtr()] = out;
    }
    bool holds(QualType type)
    {
        for (const Place &place : places_of(type))
            if (place.address)
                return true;
        return false;
    }
    bool alike(QualType a, QualType b)
    {
        const std::vector<Place> &x = places_of(a), &y = places_of(b);
        for (size_t i = 0; i < x.size() && i < y.size(); i++)
            if (!(x[i] == y[i]))
                return false;
        return !x.empty() && !y.empty();
    }
    static bool bytes(QualType type) { return type->isVoidType() || type->isCharType(); }
    QualType element(QualType type)
    {
        while (const ArrayType *array = context.getAsArrayType(type))
            type = array->getElementType();
        return bare(type);
    }

    // --- places -------------------------------------------------------------------------

    static std::string shown(const Place &place)
    {
        return place.address ? "an address" : std::to_string(place.size) + " bytes";
    }

    void say(const char *kind, SourceLocation where, QualType from, QualType to, const std::string &more = "")
    {
        say_words(kind, where, from.isNull() ? "" : bare(from).getAsString(), to.isNull() ? "" : bare(to).getAsString(), more);
    }
    void say_words(const char *kind, SourceLocation where, const std::string &from, const std::string &to,
                   const std::string &more = "")
    {
        SourceManager &sources = context.getSourceManager();
        PresumedLoc at = sources.getPresumedLoc(sources.getExpansionLoc(where));
        if (at.isInvalid() || !strstr(at.getFilename(), "/src/"))
            return;
        std::ostringstream line;
        line << kind << '\t' << at.getFilename() << '\t' << at.getLine() << '\t' << from << '\t' << to << '\t' << more;
        if (said.insert(line.str()).second)
            llvm::outs() << line.str() << '\n';
    }

    // The place given, without its conversions; what a call gives as bytes is
    // whatever it's cast to
    QualType given(const Expr *from)
    {
        from = from->IgnoreParenImpCasts();
        QualType type = from->getType();
        if (type->isPointerType())
            return element(type->getPointeeType());
        if (type->isArrayType())
            return element(type);
        return QualType();
    }

    void compare(SourceLocation where, QualType from, QualType to)
    {
        if (from.isNull() || to.isNull() || from->isDependentType() || to->isDependentType()
            || bytes(from) && !holds(to) || bytes(to) && !holds(from) || from->isVoidType() || to->isVoidType()
            || from == to)
            return;
        bool a = holds(from), b = holds(to);
        if (!a && !b || alike(from, to))
            return;
        if (from->isIncompleteType() || to->isIncompleteType()) {
            say("unknown", where, from, to);
            return;
        }
        const std::vector<Place> &x = places_of(from), &y = places_of(to);
        size_t i = 0;
        while (i < x.size() && i < y.size() && x[i] == y[i])
            i++;
        std::string first;
        if (i < x.size() && i < y.size())
            first = "at " + std::to_string(x[i].at) + ": " + shown(x[i]) + "|" + std::to_string(y[i].at) + ": " + shown(y[i]);
        say(a != b ? "field" : "object", where, from, to, first);
    }

    static const FunctionProtoType *function(QualType type)
    {
        type = bare(type);
        if (type->isMemberFunctionPointerType())
            type = type->castAs<MemberPointerType>()->getPointeeType();
        else if (type->isPointerType())
            type = type->getPointeeType();
        return type->getAs<FunctionProtoType>();
    }

    bool VisitExplicitCastExpr(ExplicitCastExpr *cast)
    {
        cast_kept(cast);
        const Expr *from = cast->getSubExprAsWritten();
        if (cast->getType()->isDependentType() || from->getType()->isDependentType())
            return true;
        // Between an address and a narrower number, by whatever is between
        const Expr *first = from->IgnoreParenCasts();
        if (!isa<CastExpr>(from->IgnoreParenImpCasts()) || first == from)
            ;
        else if (is_address(bare(first->getType())) && cast->getType()->isIntegerType()
                 && context.getTypeSize(cast->getType()) < 64)
            say("cut", cast->getBeginLoc(), first->getType(), cast->getType());
        else if (first->getType()->isIntegerType() && context.getTypeSize(first->getType()) < 64
                 && !isa<IntegerLiteral>(first) && is_address(bare(cast->getType())))
            say("cut", cast->getBeginLoc(), first->getType(), cast->getType());
        const FunctionProtoType *a = function(from->IgnoreParenImpCasts()->getType());
        const FunctionProtoType *b = function(cast->getType());
        // (void (*)() is any function's address on its way)
        if (a && b && a->getNumParams() && b->getNumParams()) {
            bool wrong = a->getNumParams() != b->getNumParams();
            for (unsigned i = 0; !wrong && i < a->getNumParams(); i++)
                wrong = is_address(bare(a->getParamType(i))) != is_address(bare(b->getParamType(i)))
                        || a->getParamType(i)->isFloatingType() != b->getParamType(i)->isFloatingType();
            if (wrong || is_address(bare(a->getReturnType())) != is_address(bare(b->getReturnType())))
                say("call", cast->getBeginLoc(), from->IgnoreParenImpCasts()->getType(), cast->getType());
            return true;
        }
        QualType to = cast->getTypeAsWritten();
        if (to->isReferenceType())
            compare(cast->getBeginLoc(), element(from->getType()), element(to->getPointeeType()));
        else if (to->isPointerType())
            compare(cast->getBeginLoc(), given(from), element(to->getPointeeType()));
        return true;
    }

    static bool number(const Expr *e, const ASTContext &context, uint64_t &value)
    {
        const IntegerLiteral *literal = dyn_cast<IntegerLiteral>(e->IgnoreParenCasts());
        if (literal)
            value = literal->getValue().getLimitedValue();
        return literal != 0;
    }

    bool VisitBinaryOperator(BinaryOperator *sum)
    {
        if (!sum->isAdditiveOp() && sum->getOpcode() != BO_AddAssign && sum->getOpcode() != BO_SubAssign)
            return true;
        const Expr *sides[] = {sum->getLHS(), sum->getRHS()};
        for (int i = 0; i < 2; i++) {
            uint64_t value;
            QualType type = sides[i]->getType();
            if (!type->isPointerType() || !bytes(bare(type->getPointeeType()))
                || !number(sides[!i], context, value) || !value)
                continue;
            QualType from = given(sides[i]->IgnoreParenCasts());
            if (!from.isNull() && !bytes(from) && holds(from))
                say("offset", sum->getBeginLoc(), from, type);
        }
        return true;
    }

    // A size that's a number, or counts in 4s; and one of something without
    // addresses
    bool narrow(const Stmt *size, QualType &of)
    {
        if (const UnaryExprOrTypeTraitExpr *e = dyn_cast<UnaryExprOrTypeTraitExpr>(size)) {
            if (e->getKind() != UETT_SizeOf || e->getTypeOfArgument()->isDependentType())
                return false;
            of = e->getTypeOfArgument();
            return !holds(of);
        }
        if (const IntegerLiteral *literal = dyn_cast<IntegerLiteral>(size))
            return literal->getValue().getLimitedValue() >= 2;
        if (const ConditionalOperator *either = dyn_cast<ConditionalOperator>(size))
            return narrow(either->getTrueExpr(), of) || narrow(either->getFalseExpr(), of);
        for (const Stmt *part : size->children())
            if (part && narrow(part, of))
                return true;
        return false;
    }
    bool wide_size(const Stmt *size)
    {
        if (const UnaryExprOrTypeTraitExpr *e = dyn_cast<UnaryExprOrTypeTraitExpr>(size))
            return e->getKind() == UETT_SizeOf && !e->getTypeOfArgument()->isDependentType()
                   && holds(e->getTypeOfArgument());
        for (const Stmt *part : size->children())
            if (part && wide_size(part))
                return true;
        return false;
    }

    // By what they take, not by name: the game has its own of all these, whose
    // names change
    static bool allocates(const FunctionDecl *callee)
    {
        return callee->getReturnType()->isVoidPointerType() && callee->getNumParams()
               && callee->getParamDecl(0)->getType()->isIntegerType();
    }
    static bool takes_bytes(const FunctionDecl *callee)
    {
        for (const ParmVarDecl *parameter : callee->parameters())
            if (parameter->getType()->isVoidPointerType())
                return true;
        return false;
    }

    // Memory asked for, and what it's for
    bool VisitCStyleCastExpr(CStyleCastExpr *cast)
    {
        const CallExpr *call = dyn_cast<CallExpr>(cast->getSubExpr()->IgnoreParenImpCasts());
        const FunctionDecl *callee = call ? call->getDirectCallee() : 0;
        if (!callee || !allocates(callee) || !cast->getType()->isPointerType())
            return true;
        QualType to = element(cast->getType()->getPointeeType()), of;
        if (to->isDependentType() || bytes(to))
            return true;
        if (holds(to) ? narrow(call->getArg(0), of) && !wide_size(call->getArg(0)) : wide_size(call->getArg(0)))
            say("size", cast->getBeginLoc(), of, to);
        return true;
    }

    bool VisitCallExpr(CallExpr *call)
    {
        given_kept(call);
        const FunctionDecl *callee = call->getDirectCallee();
        if (!callee || call->isTypeDependent())
            return true;
        std::string name = callee->getNameAsString();
        if (takes_bytes(callee)) {
            // One size that's right is enough: the other number is how many
            bool right = false;
            for (const Expr *argument : call->arguments())
                right |= argument->getType()->isIntegerType() && wide_size(argument);
            for (unsigned i = 0; i < call->getNumArgs(); i++) {
                if (i >= callee->getNumParams() || !callee->getParamDecl(i)->getType()->isVoidPointerType())
                    continue;
                QualType to = given(call->getArg(i)->IgnoreParenCasts()), of;
                if (right && !to.isNull() && holds(to))
                    continue;
                if (to.isNull() || to->isDependentType() || bytes(to))
                    continue;
                for (unsigned j = 0; j < call->getNumArgs(); j++)
                    if (j != i && call->getArg(j)->getType()->isIntegerType()
                        && (holds(to) ? narrow(call->getArg(j), of) && !wide_size(call->getArg(j))
                                      : wide_size(call->getArg(j))))
                        say("size", call->getBeginLoc(), of, to);
            }
        }
        // The streams' reads and writes
        bool moved = StringRef(name).contains_insensitive("read")
                     || StringRef(name).contains_insensitive("write") || StringRef(name).contains_insensitive("serial");
        for (unsigned i = 0; moved && i < call->getNumArgs(); i++) {
            const Expr *argument = call->getArg(i);
            if (argument->getType()->isIntegerType() && wide_size(argument))
                say("saved", call->getBeginLoc(), QualType(), QualType());
            QualType to = argument->getType()->isIntegerType() ? QualType() : given(argument->IgnoreParenCasts());
            if (!to.isNull() && !to->isDependentType() && !bytes(to) && holds(to) && !to->isRecordType())
                say("saved", call->getBeginLoc(), to, QualType());
        }
        if (callee->isVariadic())
            for (unsigned i = callee->getNumParams(); i < call->getNumArgs(); i++) {
                uint64_t value;
                if (call->getArg(i)->getType()->isRecordType())
                    say("zero", call->getBeginLoc(), call->getArg(i)->getType(), QualType());
                if (call->getArg(i)->getType()->isIntegerType() && number(call->getArg(i), context, value) && !value)
                    say("zero", call->getBeginLoc(), QualType(), QualType());
            }
        return true;
    }

    // How a value goes to a function and back: an address, a number, one with
    // a point, a class by its bytes or, with a copying of its own, by address
    std::string passed(QualType type)
    {
        type = bare(type);
        if (type->isVoidType())
            return "nothing";
        if (is_address(type) || type->isArrayType() || type->isFunctionType())
            return "address";
        if (type->isFloatingType())
            return "float" + std::to_string(context.getTypeSize(type));
        if (const CXXRecordDecl *record = type->getAsCXXRecordDecl()) {
            record = record->getDefinition();
            if (!record)
                return "class";
            return (record->canPassInRegisters() ? "bytes" : "place of")
                   + std::to_string(context.getTypeSizeInChars(type).getQuantity());
        }
        return context.getTypeSize(type) > 32 ? "long" : "number";
    }

    bool VisitFunctionDecl(FunctionDecl *function)
    {
        if (!function->isExternC() || function->getType()->isDependentType())
            return true;
        SourceManager &sources = context.getSourceManager();
        PresumedLoc at = sources.getPresumedLoc(sources.getExpansionLoc(function->getLocation()));
        if (at.isInvalid() || !strstr(at.getFilename(), "/src/"))
            return true;
        std::string way = passed(function->getReturnType()) + " (";
        for (const ParmVarDecl *one : function->parameters())
            way += (way.back() == '(' ? "" : ", ") + passed(one->getType());
        way += function->isVariadic() ? ", ...)" : ")";
        llvm::outs() << "abi\t" << at.getFilename() << '\t' << at.getLine() << '\t' << function->getNameAsString()
                     << '\t' << way << '\t' << (function->isThisDeclarationADefinition() ? "here" : "") << '\n';
        return true;
    }

    // --- floats: what an x87 keeps longer than a float ----------------------------------

    static bool is_float(const Expr *e) { return bare(e->getType())->isSpecificBuiltinType(BuiltinType::Float); }
    static bool arithmetic(const Expr *e)
    {
        const BinaryOperator *sum = dyn_cast<BinaryOperator>(e);
        return sum && is_float(sum) && (sum->isAdditiveOp() || sum->isMultiplicativeOp());
    }
    // How many operations are between an expression and what's in memory
    static int steps(const Expr *e)
    {
        e = e->IgnoreParenImpCasts();
        if (const UnaryOperator *sign = dyn_cast<UnaryOperator>(e))
            return sign->getOpcode() == UO_Minus || sign->getOpcode() == UO_Plus ? steps(sign->getSubExpr()) : 0;
        if (const ConditionalOperator *either = dyn_cast<ConditionalOperator>(e))
            return std::max(steps(either->getTrueExpr()), steps(either->getFalseExpr()));
        if (!arithmetic(e))
            return 0;
        const BinaryOperator *sum = cast<BinaryOperator>(e);
        return 1 + steps(sum->getLHS()) + steps(sum->getRHS());
    }
    void say_float(SourceLocation where, const char *use, int count)
    {
        say_words("float", where, std::to_string(count), use);
    }

    bool VisitCompoundAssignOperator(CompoundAssignOperator *sum)
    {
        if (is_float(sum) && steps(sum->getRHS()) > 0)
            say_float(sum->getBeginLoc(), "stored", 1 + steps(sum->getRHS()));
        return true;
    }

    bool VisitExpr(Expr *e)
    {
        if (e->isValueDependent() || e->isTypeDependent() || !arithmetic(e))
            return true;
        int count = steps(e);
        // Outwards to who takes the value
        DynTypedNode node = DynTypedNode::create(*e);
        for (;;) {
            auto parents = context.getParents(node);
            if (parents.empty())
                return true;
            node = parents[0];
            const Expr *outer = node.get<Expr>();
            if (!outer) {
                if (count > 1)
                    say_float(e->getBeginLoc(), node.get<ReturnStmt>() ? "returned" : "stored", count);
                return true;
            }
            if (isa<ParenExpr>(outer) || isa<ConditionalOperator>(outer) && is_float(outer) || isa<UnaryOperator>(outer) && is_float(outer))
                continue;
            if (const CastExpr *cast = dyn_cast<CastExpr>(outer)) {
                switch (cast->getCastKind()) {
                case CK_FloatingToIntegral:
                case CK_FloatingToBoolean:
                    say_float(e->getBeginLoc(), "converted", count);
                    return true;
                case CK_FloatingCast:
                    if (is_float(outer))
                        continue;
                    say_float(e->getBeginLoc(), "widened", count);
                    return true;
                default:
                    continue;
                }
            }
            if (arithmetic(outer))
                return true;                // a part of that one
            if (const BinaryOperator *two = dyn_cast<BinaryOperator>(outer))
                if (two->isComparisonOp()) {
                    say_float(e->getBeginLoc(), "compared", count);
                    return true;
                }
            if (isa<CompoundAssignOperator>(outer))
                return true;                // its own line
            if (count > 1)
                say_float(e->getBeginLoc(), isa<CallExpr>(outer) || isa<CXXConstructExpr>(outer) ? "given" : "stored", count);
            return true;
        }
    }

    // --- floats: what C++ rounds and VC6's code doesn't ---------------------------------

    // Whether a value has more bits than a float's before it's made one
    static bool computed(const Expr *e)
    {
        e = e->IgnoreParenCasts();
        if (!e->getType()->isRealFloatingType())    // (a float has every number of 24 bits)
            return e->getType()->isIntegerType() && (e->getType()->isSpecificBuiltinType(BuiltinType::LongLong)
                                                     || e->getType()->isSpecificBuiltinType(BuiltinType::UInt)
                                                     || e->getType()->isSpecificBuiltinType(BuiltinType::ULong));
        if (const UnaryOperator *sign = dyn_cast<UnaryOperator>(e))
            return sign->getOpcode() == UO_Minus && computed(sign->getSubExpr());
        if (const ConditionalOperator *either = dyn_cast<ConditionalOperator>(e))
            return computed(either->getTrueExpr()) || computed(either->getFalseExpr());
        if (const BinaryOperator *sum = dyn_cast<BinaryOperator>(e))
            return sum->isAdditiveOp() || sum->isMultiplicativeOp();
        return !isa<FloatingLiteral>(e) && !is_float(e);
    }
    static bool in_place(const FunctionDecl *called)
    {
        const FunctionDecl *body = nullptr;
        return called && called->hasBody(body) && body->isInlined();
    }
    void say_kept(const Expr *e, const char *use) { say_words("kept", e->getBeginLoc(), "", use); }

    bool cast_kept(const ExplicitCastExpr *cast)
    {
        if (cast->isValueDependent() || cast->isTypeDependent() || !is_float(cast) || !computed(cast->getSubExpr()))
            return true;
        DynTypedNode node = DynTypedNode::create(*cast);
        for (;;) {
            auto parents = context.getParents(node);
            if (parents.empty())
                return true;
            node = parents[0];
            const Expr *outer = node.get<Expr>();
            if (!outer)
                return true;                // it's stored, or a result, which has its own line
            if (isa<ParenExpr>(outer) || isa<ConditionalOperator>(outer) || isa<ImplicitCastExpr>(outer) && is_float(outer))
                continue;
            if (const BinaryOperator *two = dyn_cast<BinaryOperator>(outer))
                if (two->getOpcode() == BO_Assign)
                    return true;
            if (!isa<CallExpr>(outer) && !isa<CXXConstructExpr>(outer) && !isa<InitListExpr>(outer))
                say_kept(cast, "cast");
            return true;
        }
    }

    bool VisitReturnStmt(ReturnStmt *given)
    {
        const Expr *e = given->getRetValue();
        if (!e || e->isValueDependent() || e->isTypeDependent() || !is_float(e) || !computed(e))
            return true;
        DynTypedNode node = DynTypedNode::create(*given);
        while (!node.get<FunctionDecl>()) {
            auto parents = context.getParents(node);
            if (parents.empty())
                return true;
            node = parents[0];
        }
        say_kept(e, in_place(node.get<FunctionDecl>()) ? "result in place" : "result");
        return true;
    }

    bool given_kept(const CallExpr *call)
    {
        const FunctionDecl *called = call->getDirectCallee();
        if (call->isValueDependent() || call->isTypeDependent() || !in_place(called))
            return true;
        unsigned first = isa<CXXOperatorCallExpr>(call) && isa<CXXMethodDecl>(called) ? 1 : 0;
        for (unsigned i = first; i < call->getNumArgs() && i - first < called->getNumParams(); i++)
            if (bare(called->getParamDecl(i - first)->getType())->isSpecificBuiltinType(BuiltinType::Float)
                && computed(call->getArg(i)))
                say_kept(call->getArg(i), "given in place");
        return true;
    }

    // What a virtual call gives back, where it's looked at
    bool VisitCXXMemberCallExpr(CXXMemberCallExpr *call)
    {
        const CXXMethodDecl *method = call->getMethodDecl();
        if (!method || !method->isVirtual() || call->getType()->isVoidType())
            return true;
        const Stmt *inner = call;
        DynTypedNode node = DynTypedNode::create(*call);
        for (;;) {
            auto parents = context.getParents(node);
            if (parents.empty())
                return true;
            node = parents[0];
            const Stmt *outer = node.get<Stmt>();
            bool looked = !outer;                               // a variable begins with it
            if (outer && isa<Expr>(outer)) {
                const BinaryOperator *two = dyn_cast<BinaryOperator>(outer);
                if (outer->getStmtClass() == Stmt::ParenExprClass || isa<ExprWithCleanups>(outer)
                    || two && two->getOpcode() == BO_Comma && two->getRHS() == inner) {
                    inner = outer;
                    continue;
                }
                const CastExpr *cast = dyn_cast<CastExpr>(outer);
                looked = !(cast && cast->getCastKind() == CK_ToVoid || two && two->getOpcode() == BO_Comma);
            } else if (const IfStmt *one = dyn_cast_or_null<IfStmt>(outer))
                looked = one->getCond() == inner;
            else if (const WhileStmt *loop = dyn_cast_or_null<WhileStmt>(outer))
                looked = loop->getCond() == inner;
            else if (const DoStmt *loop = dyn_cast_or_null<DoStmt>(outer))
                looked = loop->getCond() == inner;
            else if (const ForStmt *loop = dyn_cast_or_null<ForStmt>(outer))
                looked = loop->getCond() == inner;
            else if (outer)
                looked = isa<ReturnStmt>(outer) || isa<SwitchStmt>(outer);
            if (looked)
                say_words("result", call->getBeginLoc(), method->getQualifiedNameAsString(), call->getType().getAsString());
            return true;
        }
    }

    bool VisitCXXRecordDecl(CXXRecordDecl *record)
    {
        if (!record->isUnion() || !record->isCompleteDefinition() || record->isDependentType())
            return true;
        QualType first;
        for (const FieldDecl *field : record->fields()) {
            if (first.isNull())
                first = field->getType();
            else if (!alike(first, field->getType()))
                say("union", record->getBeginLoc(), first, field->getType());
        }
        return true;
    }

private:
    ASTContext &context;
    std::map<void *, std::vector<Place>> known;
    std::set<std::string> said;
};

class Consumer : public ASTConsumer {
    void HandleTranslationUnit(ASTContext &context) override
    {
        Reader(context).TraverseDecl(context.getTranslationUnitDecl());
    }
};
class Action : public ASTFrontendAction {
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &, StringRef) override
    {
        return std::make_unique<Consumer>();
    }
};

// port_width FILE FLAGS...
int main(int count, char **arguments)
{
    std::ifstream file(arguments[1]);
    std::stringstream text;
    text << file.rdbuf();
    std::vector<std::string> flags(arguments + 2, arguments + count);
    return !tooling::runToolOnCodeWithArgs(std::make_unique<Action>(), text.str(), flags, arguments[1], "clang++");
}
