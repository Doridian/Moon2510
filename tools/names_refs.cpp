// Where src/ names things, as clang understands it: tools/names.py's helper
// (docs/NAMING.md), which builds it and reads what it prints.
//
//   names_refs ROOT NAMES|- FILE... -- FLAGS...
//
// For each identifier in a file under ROOT that declares or uses something
// also declared there, one line, once:
//   file  offset  name  kind  owner  what  at
// kind: field, method, function, global, local, type, constant, none (a
// member of a template's parameter, where no instantiation says whose it is).
// owner: the class a member is declared in, without a template's arguments; of
// a member of an unnamed struct or union the named one around it; "-" outside.
// what: declared, used, based (a class's own line, a base of it the owner), or pasted (made by ## in a macro: file and offset are
// the macro's use). at: a field's offset in bytes, "virtual" of such a
// method, or "-".
// NAMES is a file with the only names to print, one a line; "-" prints all.
// A template's body is read once for each instantiation, so a member of its
// parameter has a line for each class it's used with.
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/RecordLayout.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Lex/Lexer.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"

#include <cstdio>
#include <fstream>
#include <set>
#include <string>

using namespace clang;

static std::string g_root;
static std::set<std::string> g_names;
static std::set<std::string> g_said;

class Visitor : public RecursiveASTVisitor<Visitor> {
public:
    explicit Visitor(ASTContext &context) : context(context), sources(context.getSourceManager()) {}

    bool shouldVisitTemplateInstantiations() const { return true; }

    bool VisitNamedDecl(NamedDecl *d)
    {
        if (!d->isImplicit())
            say(d->getLocation(), d, "declared");
        return true;
    }

    // "based": the class's own line again, with a base of it for the owner
    bool VisitCXXRecordDecl(CXXRecordDecl *d)
    {
        if (d->isThisDeclarationADefinition() && d->getIdentifier())
            for (const CXXBaseSpecifier &b : d->bases())
                if (const CXXRecordDecl *r = b.getType()->getAsCXXRecordDecl())
                    line(d->getLocation(), d->getName().str(), "type", owner_of(r), "based", "-");
        return true;
    }

    bool VisitMemberExpr(MemberExpr *e)
    {
        say(e->getMemberLoc(), e->getMemberDecl(), "used");
        return true;
    }

    bool VisitDeclRefExpr(DeclRefExpr *e)
    {
        say(e->getLocation(), e->getDecl(), "used");
        return true;
    }

    bool VisitUnresolvedMemberExpr(UnresolvedMemberExpr *e)
    {
        for (NamedDecl *d : e->decls())
            say(e->getMemberLoc(), d, "used");
        return true;
    }

    bool VisitUnresolvedLookupExpr(UnresolvedLookupExpr *e)
    {
        for (NamedDecl *d : e->decls())
            say(e->getNameLoc(), d, "used");
        return true;
    }

    bool VisitCXXDependentScopeMemberExpr(CXXDependentScopeMemberExpr *e)
    {
        nobodys(e->getMemberLoc(), e->getMember());
        return true;
    }

    bool VisitDependentScopeDeclRefExpr(DependentScopeDeclRefExpr *e)
    {
        nobodys(e->getLocation(), e->getDeclName());
        return true;
    }

    bool VisitCXXUnresolvedConstructExpr(CXXUnresolvedConstructExpr *) { return true; }

    bool VisitOffsetOfExpr(OffsetOfExpr *e)
    {
        for (unsigned i = 0; i < e->getNumComponents(); i++)
            if (e->getComponent(i).getKind() == OffsetOfNode::Field)
                say(e->getComponent(i).getEndLoc(), e->getComponent(i).getField(), "used");
        return true;
    }

    bool VisitDesignatedInitExpr(DesignatedInitExpr *e)
    {
        for (auto &one : e->designators())
            if (one.isFieldDesignator() && one.getFieldDecl())
                say(one.getFieldLoc(), one.getFieldDecl(), "used");
        return true;
    }

    bool VisitCXXConstructorDecl(CXXConstructorDecl *d)
    {
        for (CXXCtorInitializer *i : d->inits())
            if (i->isWritten() && i->isAnyMemberInitializer())
                say(i->getMemberLocation(), i->getAnyMember(), "used");
        return true;
    }

    bool VisitTagTypeLoc(TagTypeLoc l)
    {
        say(l.getNameLoc(), l.getDecl(), "used");
        return true;
    }

    bool VisitInjectedClassNameTypeLoc(InjectedClassNameTypeLoc l)
    {
        say(l.getNameLoc(), l.getDecl(), "used");
        return true;
    }

    bool VisitTypedefTypeLoc(TypedefTypeLoc l)
    {
        say(l.getNameLoc(), l.getDecl(), "used");
        return true;
    }

    bool VisitTemplateSpecializationTypeLoc(TemplateSpecializationTypeLoc l)
    {
        if (TemplateDecl *d = l.getTypePtr()->getTemplateName().getAsTemplateDecl())
            say(l.getTemplateNameLoc(), d, "used");
        return true;
    }

private:
    ASTContext &context;
    SourceManager &sources;

    // The path below the root and the offset, or false
    bool place(SourceLocation at, std::string &file, unsigned &offset, bool &pasted)
    {
        if (at.isInvalid())
            return false;
        pasted = false;
        SourceLocation spelled = sources.getSpellingLoc(at);
        if (sources.isWrittenInScratchSpace(spelled)) {
            pasted = true;
            spelled = sources.getExpansionLoc(at);
        }
        auto entry = sources.getFileEntryRefForID(sources.getFileID(spelled));
        if (!entry)
            return false;
        llvm::SmallString<256> real;
        if (llvm::sys::fs::real_path(entry->getName(), real))
            return false;
        file = std::string(real);
        if (file.compare(0, g_root.size(), g_root) != 0)
            return false;
        file = file.substr(g_root.size());
        offset = sources.getFileOffset(spelled);
        return true;
    }

    void line(SourceLocation at, const std::string &name, const char *kind, const std::string &owner,
              const char *what, const std::string &offset_in_class)
    {
        if (name.empty() || (!g_names.empty() && !g_names.count(name)))
            return;
        std::string file;
        unsigned offset;
        bool pasted;
        if (!place(at, file, offset, pasted))
            return;
        std::string text = file + "\t" + std::to_string(offset) + "\t" + name + "\t" + kind + "\t" + owner + "\t"
            + (pasted ? "pasted" : what) + "\t" + offset_in_class;
        if (g_said.insert(text).second)
            printf("%s\n", text.c_str());
    }

    void nobodys(SourceLocation at, DeclarationName name)
    {
        if (name.isIdentifier())
            line(at, name.getAsString(), "none", "-", "used", "-");
    }

    static std::string owner_of(const DeclContext *c)
    {
        std::string out;
        for (; c && !c->isTranslationUnit(); c = c->getParent()) {
            const auto *r = dyn_cast<TagDecl>(c);
            if (r && r->getIdentifier())
                out = r->getName().str() + (out.empty() ? "" : "::" + out);
            if (isa<FunctionDecl>(c))
                break;
        }
        return out.empty() ? "-" : out;
    }

    void say(SourceLocation at, const NamedDecl *d, const char *what)
    {
        if (!d || !d->getDeclName().isIdentifier() || !d->getIdentifier())
            return;
        std::string file;
        unsigned offset;
        bool pasted;
        // what Windows' headers and the compiler declare isn't ours to name,
        // but may stand where a name of ours is meant: it's said with its kind
        const char *kind = "type";
        std::string offset_in_class = "-";
        const DeclContext *owner = nullptr;
        const FieldDecl *field = dyn_cast<FieldDecl>(d);
        if (const auto *i = dyn_cast<IndirectFieldDecl>(d))
            field = i->getAnonField();
        if (field) {
            kind = "field";
            owner = field->getParent();
            const RecordDecl *r = field->getParent();
            if (r->isCompleteDefinition() && !r->isInvalidDecl() && !r->isDependentContext() && !field->isInvalidDecl())
                offset_in_class = std::to_string(context.getFieldOffset(field) / 8);
        } else if (const auto *m = dyn_cast<CXXMethodDecl>(d)) {
            kind = "method";
            offset_in_class = m->isVirtual() ? "virtual" : "-";
            owner = d->getDeclContext();
        } else if (isa<FunctionDecl>(d) || isa<FunctionTemplateDecl>(d)) {
            const auto *t = dyn_cast<FunctionTemplateDecl>(d);
            bool member = t ? isa<CXXMethodDecl>(t->getTemplatedDecl()) : false;
            kind = member ? "method" : "function";
            owner = member ? d->getDeclContext() : nullptr;
        } else if (const auto *v = dyn_cast<VarDecl>(d)) {
            if (v->isStaticDataMember()) {
                kind = "global";
                owner = v->getDeclContext();
            } else {
                kind = v->getDeclContext()->isFunctionOrMethod() || isa<ParmVarDecl>(v) ? "local" : "global";
            }
        } else if (isa<EnumConstantDecl>(d)) {
            kind = "constant";
            const auto *e = cast<EnumDecl>(d->getDeclContext());
            owner = e->isScoped() ? static_cast<const DeclContext *>(e) : e->getDeclContext();
        } else if (isa<TemplateTypeParmDecl>(d)) {
            kind = "local";
        } else if (isa<TypeDecl>(d) || isa<ClassTemplateDecl>(d)) {
            if (d->getDeclContext()->isRecord())
                owner = d->getDeclContext();
        } else {
            return;
        }
        if (!place(d->getLocation(), file, offset, pasted) && !place(at, file, offset, pasted))
            return;
        line(at, d->getName().str(), kind, owner ? owner_of(owner) : "-", what, offset_in_class);
    }
};

class Consumer : public ASTConsumer {
public:
    void HandleTranslationUnit(ASTContext &context) override
    {
        Visitor(context).TraverseDecl(context.getTranslationUnitDecl());
    }
};

class Action : public ASTFrontendAction {
public:
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &compiler, StringRef) override
    {
        compiler.getDiagnostics().setClient(new IgnoringDiagConsumer);
        return std::make_unique<Consumer>();
    }
};

int main(int argc, char **argv)
{
    if (argc < 5)
        return 2;
    g_root = argv[1];
    if (g_root.back() != '/')
        g_root += '/';
    if (std::string(argv[2]) != "-") {
        std::ifstream in(argv[2]);
        for (std::string one; std::getline(in, one);)
            g_names.insert(one);
    }
    std::vector<std::string> files, flags;
    bool after = false;
    for (int i = 3; i < argc; i++) {
        if (!after && std::string(argv[i]) == "--")
            after = true;
        else
            (after ? flags : files).push_back(argv[i]);
    }
    tooling::FixedCompilationDatabase database(g_root, flags);
    tooling::ClangTool tool(database, files);
    tool.setPrintErrorMessage(false);
    tool.clearArgumentsAdjusters();
    tool.appendArgumentsAdjuster(tooling::getClangSyntaxOnlyAdjuster());
    tool.run(tooling::newFrontendActionFactory<Action>().get());
    return 0;
}
