#include "AsherUtils.h"
#include "AsherUtilsStyle.h"
#include "AsherUtilsCommands.h"
#include "SCharacterCreationWindow.h"
#include "LevelEditor.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"

static const FName AsherUtilsTabName("AsherUtils");

#define LOCTEXT_NAMESPACE "FAsherUtilsModule"

void FAsherUtilsModule::StartupModule()
{
	FAsherUtilsStyle::Initialize();
	FAsherUtilsStyle::ReloadTextures();

	FAsherUtilsCommands::Register();
	
	PluginCommands = MakeShareable(new FUICommandList);

	PluginCommands->MapAction(
		FAsherUtilsCommands::Get().CreateCharacterDataAsset,
		FExecuteAction::CreateRaw(this, &FAsherUtilsModule::OnCreateCharacterDataAssetClicked),
		FCanExecuteAction());

	// Register menu extensions using the 4.23 method
	FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");
	
	// Add toolbar button
	TSharedPtr<FExtender> ToolbarExtender = MakeShareable(new FExtender);
	ToolbarExtender->AddToolBarExtension("Settings", EExtensionHook::After, PluginCommands, FToolBarExtensionDelegate::CreateRaw(this, &FAsherUtilsModule::AddToolbarExtension));
	LevelEditorModule.GetToolBarExtensibilityManager()->AddExtender(ToolbarExtender);
	
	// Add menu item
	TSharedPtr<FExtender> MenuExtender = MakeShareable(new FExtender);
	MenuExtender->AddMenuExtension("WindowLayout", EExtensionHook::After, PluginCommands, FMenuExtensionDelegate::CreateRaw(this, &FAsherUtilsModule::AddMenuExtension));
	LevelEditorModule.GetMenuExtensibilityManager()->AddExtender(MenuExtender);
}

void FAsherUtilsModule::ShutdownModule()
{
	FAsherUtilsStyle::Shutdown();
	FAsherUtilsCommands::Unregister();
}

void FAsherUtilsModule::AddToolbarExtension(FToolBarBuilder& Builder)
{
	Builder.AddToolBarButton(FAsherUtilsCommands::Get().CreateCharacterDataAsset);
}

void FAsherUtilsModule::AddMenuExtension(FMenuBuilder& Builder)
{
	Builder.AddMenuEntry(FAsherUtilsCommands::Get().CreateCharacterDataAsset);
}

void FAsherUtilsModule::OnCreateCharacterDataAssetClicked()
{
	TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(LOCTEXT("CharacterCreationWindowTitle", "Create Character Data Asset"))
		.ClientSize(FVector2D(500, 700))
		.SupportsMaximize(false)
		.SupportsMinimize(false);

	TSharedRef<SCharacterCreationWindow> CharacterCreationWindow = SNew(SCharacterCreationWindow);
	
	// Store parent window reference
	const_cast<SCharacterCreationWindow&>(CharacterCreationWindow.Get()).ParentWindow = Window;

	Window->SetContent(CharacterCreationWindow);

	FSlateApplication::Get().AddWindow(Window);
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FAsherUtilsModule, AsherUtils)
